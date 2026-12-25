// The Wind Waker executable: SDL window and OpenGL ES context, Starlet's renderer on
// the GPU thread, controller sampling on this thread, and the game's main() on
// the guest CPU.
#include "application/host_app.hpp"
#include "game/game_heap.hpp"
#include "game/player_options.hpp"
#include "platform/assets.hpp"
#include "platform/memory.hpp"
#include "platform/sdk_layout.hpp"

#include "starlet/ai/ai.hpp"
#include "starlet/card/card.hpp"
#include "starlet/card/sdk.hpp"
#include "starlet/dvd/dvd.hpp"
#include "starlet/gx/gles/renderer.hpp"
#include "starlet/gx_fifo/frame_trace.hpp"
#include "starlet/gx_fifo/gles_renderer.hpp"
#include "starlet/gx_fifo/gpu.hpp"
#include "starlet/gx_fifo/video.hpp"
#include "starlet/host/controllers.hpp"
#include "starlet/host/quit.hpp"
#include "starlet/os/crash_report.hpp"
#include "starlet/os/os_core.hpp"
#include "starlet/os/profiler.hpp"
#include "starlet/os/guest_cpu.hpp"
#include "starlet/os/thread_name.hpp"
#include "starlet/pad/pad.hpp"

#include <GLES3/gl31.h>
#include <SDL.h>
#ifdef PORT_HAS_OVERLAY
#include <spo.hpp>
#endif

#include <dirent.h>
#include <dlfcn.h>
#include <sys/stat.h>
#include <execinfo.h>
#include <link.h>
#include <ucontext.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

extern const char tww_port_version[];
extern "C" void tww_gx_flush_dirty_state(void);

namespace {

// A fatal signal logs where it happened (starlet::os crash report), with the executable's build
// ID, so a player's log.txt names the failure and maps onto the unstripped build. Installed before
// main, which prints the build ID.
__attribute__((constructor(101))) void report_fatal_signals() { starlet::os::install_fatal_signal_report("windwaker"); }

struct Display {
    SDL_Window* window = nullptr;
    SDL_GLContext gl = nullptr;
    // With TWW_PRESENT_THREAD, the context that draws the window and swaps on a thread of its own.
    SDL_GLContext presenter = nullptr;
    Display() {
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER)) throw std::runtime_error(SDL_GetError());
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
        // Created at the desktop's size: without a window manager (an X11 session with none)
        // a fullscreen-desktop window keeps its creation size, and 0x0 becomes 1x1.
        SDL_DisplayMode desktop{};
        if (SDL_GetDesktopDisplayMode(0, &desktop) != 0) desktop.w = desktop.h = 0;
        window = SDL_CreateWindow("The Legend of Zelda: The Wind Waker", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, desktop.w, desktop.h,
                                  SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESKTOP);
        if (window) gl = SDL_GL_CreateContext(window);
        if (!gl) throw std::runtime_error(SDL_GetError());
        // SDL's default of 0 flips mid-scanout on KMS, so a frame shows torn across a line.
        if (SDL_GL_SetSwapInterval(1) != 0) std::printf("Display: no vsync (%s)\n", SDL_GetError());
        if (std::getenv("TWW_PRESENT_THREAD") && !std::getenv("TWW_INLINE_GL")) create_presenter();
    }
    // The context that owns the window.
    SDL_GLContext front() const { return presenter ? presenter : gl; }

private:
    void create_presenter() {
        SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
        presenter = SDL_GL_CreateContext(window);
        SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 0);
        if (presenter) SDL_GL_SetSwapInterval(1);
        // The renderer's context has no window while the presenter holds it.
        if (presenter && SDL_GL_MakeCurrent(nullptr, gl) != 0) {
            SDL_GL_DeleteContext(presenter);
            presenter = nullptr;
        }
        if (presenter) std::printf("Display: presentation thread\n");
        else std::printf("Display: no presentation thread (%s)\n", SDL_GetError());
        SDL_GL_MakeCurrent(window, gl);
    }
};

std::atomic<int> drawable_width{0}, drawable_height{0};

// The settings menu and performance overlay (sbc-port-overlay). Its calls are serialized on one
// mutex: events and the controller sample run on the main thread, frames on the thread that swaps.
// Every function compiles to nothing without PORT_HAS_OVERLAY.
namespace overlay {
#ifdef PORT_HAS_OVERLAY
std::mutex lock;
bool active = false;

void* resolve(const char* name, void*) { return SDL_GL_GetProcAddress(name); }

void register_options() {
    static const char* const layouts[] = {"GameCube", "Xbox", "PlayStation", "Nintendo"};
    static_assert(sizeof layouts / sizeof layouts[0] == tww::options::button_layout_count);
    // The key keeps the settings saved while the tab was called Controls.
    spo::page game("controls", "Game");
    game.toggle("camera_invert_x", "Invert camera X", "Right stick left/right turns the view the other way (GameCube)",
                tww::options::camera_invert_x)
        .toggle("camera_invert_y", "Invert camera Y", "Right stick up/down turns the view the other way",
                tww::options::camera_invert_y)
        .toggle("aim_invert_y", "Invert aiming Y", "Left stick up/down aims the other way in first-person views",
                tww::options::aim_invert_y)
        .choice("button_icons", "Button icons", "Controller the HUD and messages show buttons for", layouts,
                tww::options::button_layout)
        .toggle("fast_text", "Fast text", "Messages appear at once; hold B to skip through them",
                tww::options::fast_text)
        .toggle("skip_song_replays", "Skip song replays", "Songs take effect without being played again",
                tww::options::skip_song_replays)
        .toggle("faster_actions", "Faster actions", "Quicker climbing, crawling, block pushing and grappling hook",
                tww::options::faster_actions)
        .toggle("swift_sail", "Swift sail", "The boat sails twice as fast, with the wind always behind it",
                tww::options::swift_sail);
    if (game.result() != SPO_OK) std::printf("Overlay: Game tab incomplete (%d)\n", int(game.result()));
}

// The GL context current on the calling thread.
void init() {
    mkdir("conf", 0755);
    spo_config config{};
    config.struct_size = sizeof config;
    config.abi_version = SPO_ABI_VERSION;
    config.get_proc_address = resolve;
    config.config_path = "conf/overlay.ini";
    config.port_name = "The Legend of Zelda: The Wind Waker";
    config.port_version = tww_port_version;
    config.port_author = "Producdevity";
    const spo_result result = spo_init(&config);
    active = result == SPO_OK;
    if (!active) {
        std::printf("Overlay: unavailable (%d)\n", int(result));
        return;
    }
    register_options();
}
void handle(const SDL_Event& event) {
    if (!active) return;
    std::lock_guard<std::mutex> guard(lock);
    spo_handle_sdl_event(reinterpret_cast<const union SDL_Event*>(&event));
}
bool captured() {
    if (!active) return false;
    std::lock_guard<std::mutex> guard(lock);
    return spo_input_captured() != 0;
}
// Before every swap, in the context init() used; its vertex array is not shared.
void frame(int width, int height) {
    if (!active) return;
    std::lock_guard<std::mutex> guard(lock);
    spo_frame(std::uint32_t(width), std::uint32_t(height));
}
void save() {
    if (!active) return;
    std::lock_guard<std::mutex> guard(lock);
    if (spo_config_dirty()) spo_config_save();
}
// The game's frame rate, from the game thread. The overlay colours its counter against it.
void target_fps(unsigned fps) {
    static unsigned reported = 0;
    if (!active || fps == reported) return;
    std::lock_guard<std::mutex> guard(lock);
    if (spo_target_fps_set(fps) == SPO_OK) reported = fps;
}
// A safe point: the menu is closed and drained. A failed save is not retried until the next change.
void save_when_closed() {
    static bool failed = false;
    if (!active || failed) return;
    std::lock_guard<std::mutex> guard(lock);
    if (spo_input_captured() || !spo_config_dirty()) return;
    if (spo_config_save() != SPO_OK) {
        failed = true;
        std::printf("Overlay: settings not saved (%d)\n", int(spo_last_error()));
    }
}
// On the thread that drew the frames, before it releases the context.
void shutdown() {
    if (!active) return;
    std::lock_guard<std::mutex> guard(lock);
    spo_shutdown();
    active = false;
}
#else
void init() {}
void handle(const SDL_Event&) {}
bool captured() { return false; }
void frame(int, int) {}
void target_fps(unsigned) {}
void save() {}
void save_when_closed() {}
void shutdown() {}
#endif
}

// Development captures: TWW_CAPTURE_FRAMES lists swap numbers whose presented
// image is written as TWW_CAPTURE_DIR/tww-frame-N.ppm.
class Captures {
public:
    Captures() {
        const char* frames = std::getenv("TWW_CAPTURE_FRAMES");
        const char* dir = std::getenv("TWW_CAPTURE_DIR");
        directory_ = dir ? dir : "/tmp";
        for (const char* p = frames; p && *p;) {
            char* end = nullptr;
            const unsigned long n = std::strtoul(p, &end, 10);
            if (end == p) break;
            if (count_ < sizeof frames_ / sizeof frames_[0]) frames_[count_++] = n;
            p = *end ? end + 1 : end;
        }
    }
    // The thread that swaps, context current, before the swap.
    void before_swap() {
        ++swaps_;
        for (unsigned i = 0; i < count_; ++i)
            if (frames_[i] == swaps_) write(swaps_);
        if (const unsigned long shot = shot_.exchange(0)) write(shot, "tww-shot-");
    }
    // Any thread: the next presented image is written as tww-shot-ID.ppm.
    void shoot(unsigned long id) { shot_.store(id); }

private:
    void write(unsigned long frame, const char* prefix = "tww-frame-") {
        const int w = drawable_width, h = drawable_height;
        std::string pixels(std::size_t(w) * h * 4, '\0');
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, &pixels[0]);
        const std::string path = directory_ + "/" + prefix + std::to_string(frame) + ".ppm";
        if (FILE* f = std::fopen(path.c_str(), "wb")) {
            std::fprintf(f, "P6\n%d %d\n255\n", w, h);
            for (int y = h - 1; y >= 0; --y)
                for (int x = 0; x < w; ++x) std::fwrite(&pixels[(std::size_t(y) * w + x) * 4], 1, 3, f);
            std::fclose(f);
            std::printf("capture: frame %lu -> %s\n", frame, path.c_str());
        }
    }
    std::string directory_;
    std::atomic<unsigned long> shot_{0};
    unsigned long frames_[16] = {};
    unsigned count_ = 0;
    unsigned long swaps_ = 0;
};

std::atomic<unsigned long> presented_frames{0};

Captures& shared_captures() {
    static Captures captures;
    return captures;
}

// GameCube controller from the handheld's pad. Face buttons follow the printed
// Nintendo layout (A right, B below, X above, Y left); SDL names them by the
// Xbox positions, so label A reads SDL B, label B SDL A, label X SDL Y, label Y SDL X.

class Controller {
public:
    // Development: TWW_PRESS="seconds:INPUT[:milliseconds],..." holds each input at that time since
    // start, for 150 ms unless given. Inputs: A B X Y Z L R START UP DOWN LEFT RIGHT (D-pad),
    // STICK_UP/DOWN/LEFT/RIGHT and C_UP/DOWN/LEFT/RIGHT (full deflection); L and R also press their
    // analog triggers fully. SHOT writes the next presented image as TWW_CAPTURE_DIR/tww-shot-<ms>.ppm.
    Controller() {
        start_ = SDL_GetTicks();
        const char* script = std::getenv("TWW_PRESS");
        for (const char* p = script; p && *p;) {
            char* end = nullptr;
            const double seconds = std::strtod(p, &end);
            if (end == p || *end != ':') break;
            p = end + 1;
            const char* name_end = p;
            while (*name_end && *name_end != ',' && *name_end != ':') ++name_end;
            const std::string name(p, name_end);
            Uint32 hold = 150;
            if (*name_end == ':') {
                hold = Uint32(std::strtoul(name_end + 1, &end, 10));
                name_end = end;
            }
            static const struct { const char* name; std::uint16_t bits; std::int8_t sx, sy, cx, cy; } names[] = {
                {"A", 0x0100}, {"B", 0x0200}, {"X", 0x0400}, {"Y", 0x0800}, {"START", 0x1000}, {"Z", 0x0010},
                {"R", 0x0020}, {"L", 0x0040}, {"UP", 0x0008}, {"DOWN", 0x0004}, {"LEFT", 0x0001}, {"RIGHT", 0x0002},
                {"STICK_UP", 0, 0, 72}, {"STICK_DOWN", 0, 0, -72}, {"STICK_LEFT", 0, -72, 0}, {"STICK_RIGHT", 0, 72, 0},
                {"C_UP", 0, 0, 0, 0, 59}, {"C_DOWN", 0, 0, 0, 0, -59}, {"C_LEFT", 0, 0, 0, -59, 0}, {"C_RIGHT", 0, 0, 0, 59, 0}};
            for (const auto& n : names)
                if (name == n.name)
                    script_.push_back({Uint32(seconds * 1000), hold, n.bits, n.sx, n.sy, n.cx, n.cy});
            if (name == "SHOT")
                script_.push_back({Uint32(seconds * 1000), 0, 0, 0, 0, 0, 0, true, 0});
            while (*name_end && *name_end != ',') ++name_end;
            p = *name_end ? name_end + 1 : name_end;
        }
        if (std::getenv("TWW_PAD_TRACE"))
            std::printf("controller: %zu scripted presses\n", script_.size());
        attach_virtual_pad();
    }
    void sample() {
        pads_.update();
        drive_virtual_pad();
        starlet::pad::PadState state;
        // While the menu has the controller the game reads a pad at rest, still connected.
        auto raw = pads_.state(0);
        if (raw.connected && overlay::captured()) raw = starlet::host::Gamepad{true};
        const auto pad = starlet::host::to_gamecube(raw, mapping());
        if (pad.connected) {
            state.connected = true;
            state.buttons = pad.buttons;
            state.stick_x = pad.stick_x;
            state.stick_y = pad.stick_y;
            state.substick_x = pad.substick_x;
            state.substick_y = pad.substick_y;
            state.trigger_left = pad.trigger_left;
            state.trigger_right = pad.trigger_right;
        }
        // TWW_PRESS_FRAMES: script times count presented frames (game time at 30 fps) instead of
        // wall time, so a script lands on the same screens however fast the host renders.
        static const bool frame_clock = std::getenv("TWW_PRESS_FRAMES") != nullptr;
        const Uint32 now = frame_clock ? Uint32(presented_frames.load() * 1000 / 30) : SDL_GetTicks() - start_;
        static const bool trace = std::getenv("TWW_PAD_TRACE") != nullptr;
        if (trace && now / 10000 != heartbeat_) {
            heartbeat_ = now / 10000;
            std::printf("controller: %u ms sampled\n", now);
            std::fflush(stdout);
        }
        // A scripted run keeps a controller in port 1 between presses, as a player's stays connected.
        if (!script_.empty()) state.connected = true;
        for (Press& press : script_) {
            if (press.shot) {
                if (now >= press.at && !press.fired) {
                    press.fired = true;
                    shared_captures().shoot(press.at);
                }
                continue;
            }
            if (now >= press.at && now < press.at + press.hold) {
                state.connected = true;
                state.buttons |= press.buttons;
                if (press.buttons & 0x0040) state.trigger_left = 0xff;
                if (press.buttons & 0x0020) state.trigger_right = 0xff;
                if (press.stick_x || press.stick_y) {
                    state.stick_x = press.stick_x;
                    state.stick_y = press.stick_y;
                }
                if (press.c_x || press.c_y) {
                    state.substick_x = press.c_x;
                    state.substick_y = press.c_y;
                }
            }
        }
        starlet::pad::publish(0, state);
        for (unsigned channel = 1; channel < 4; ++channel) starlet::pad::publish(channel, {});
    }

private:
    // Development: TWW_VIRTUAL_PAD attaches an SDL virtual joystick laid out like the
    // handhelds' (16 buttons, 4 axes, 1 hat) of generic type, so SDL gives it no mapping of
    // its own: only an SDL_GAMECONTROLLERCONFIG line for its GUID (logged when missing)
    // makes it a controller, as on a device. TWW_VIRTUAL_PRESS="seconds:INPUT[:milliseconds],..."
    // holds its raw inputs, 150 ms unless given: bN (button N), hN.M (hat N at value M),
    // aN+ and aN- (axis N at full deflection).
    void attach_virtual_pad() {
        if (!std::getenv("TWW_VIRTUAL_PAD")) return;
        // SDL 2.0.14 API; the build's SDL headers are older, the devices' libraries newer.
        using Attach = int (*)(SDL_JoystickType, int, int, int);
        const auto attach = reinterpret_cast<Attach>(dlsym(RTLD_DEFAULT, "SDL_JoystickAttachVirtual"));
        set_button_ = reinterpret_cast<SetValue>(dlsym(RTLD_DEFAULT, "SDL_JoystickSetVirtualButton"));
        set_axis_ = reinterpret_cast<SetValue>(dlsym(RTLD_DEFAULT, "SDL_JoystickSetVirtualAxis"));
        set_hat_ = reinterpret_cast<SetValue>(dlsym(RTLD_DEFAULT, "SDL_JoystickSetVirtualHat"));
        if (!attach || !set_button_ || !set_axis_ || !set_hat_) {
            std::printf("Virtual pad: this SDL has no virtual joysticks\n");
            return;
        }
        const int index = attach(SDL_JOYSTICK_TYPE_UNKNOWN, 4, 16, 1);
        virtual_ = index >= 0 ? SDL_JoystickOpen(index) : nullptr;
        if (!virtual_) {
            std::printf("Virtual pad: %s\n", SDL_GetError());
            return;
        }
        const char* script = std::getenv("TWW_VIRTUAL_PRESS");
        for (const char* p = script; p && *p;) {
            char* end = nullptr;
            const double seconds = std::strtod(p, &end);
            if (end == p || *end != ':') break;
            p = end + 1;
            RawPress press{Uint32(seconds * 1000), 150, *p, 0, 0};
            if (*p) ++p;
            press.index = int(std::strtol(p, &end, 10));
            p = end;
            if (press.kind == 'h' && *p == '.') press.value = int(std::strtol(p + 1, &end, 10)), p = end;
            if (press.kind == 'a') press.value = *p == '-' ? -32768 : 32767, p += (*p == '+' || *p == '-');
            if (*p == ':') press.hold = Uint32(std::strtoul(p + 1, &end, 10)), p = end;
            if (press.kind == 'b' || press.kind == 'h' || press.kind == 'a') raw_.push_back(press);
            while (*p && *p != ',') ++p;
            if (*p) ++p;
        }
        std::printf("Virtual pad: %zu raw presses\n", raw_.size());
    }
    void drive_virtual_pad() {
        if (!virtual_) return;
        const Uint32 now = SDL_GetTicks() - start_;
        bool buttons[16] = {};
        Sint16 axes[4] = {};
        Uint8 hat = SDL_HAT_CENTERED;
        for (const RawPress& press : raw_) {
            if (now < press.at || now >= press.at + press.hold) continue;
            if (press.kind == 'b' && press.index < 16) buttons[press.index] = true;
            if (press.kind == 'a' && press.index < 4) axes[press.index] = Sint16(press.value);
            if (press.kind == 'h' && press.index == 0) hat = Uint8(press.value);
        }
        for (int i = 0; i < 16; ++i) set_button_(virtual_, i, buttons[i]);
        for (int i = 0; i < 4; ++i) set_axis_(virtual_, i, axes[i]);
        set_hat_(virtual_, 0, hat);
    }
    using SetValue = int (*)(SDL_Joystick*, int, int);
    struct RawPress {
        Uint32 at, hold;
        char kind;
        int index, value;
    };
    SDL_Joystick* virtual_ = nullptr;
    SetValue set_button_ = nullptr, set_axis_ = nullptr, set_hat_ = nullptr;
    std::vector<RawPress> raw_;
    // Face buttons by their printed Nintendo labels, shoulders as L and R, either trigger as
    // Z, sticks with a radial dead zone of 8000 to the console's 72 and 59.
    static const starlet::host::GameCubeMapping& mapping() {
        static const starlet::host::GameCubeMapping m = [] {
            using starlet::host::bit;
            using starlet::host::Input;
            using Shape = starlet::host::StickResponse::Shape;
            starlet::host::GameCubeMapping m;
            m.a = bit(Input::east);
            m.b = bit(Input::south);
            m.x = bit(Input::north);
            m.y = bit(Input::west);
            m.start = bit(Input::start);
            m.up = bit(Input::dpad_up);
            m.down = bit(Input::dpad_down);
            m.left = bit(Input::dpad_left);
            m.right = bit(Input::dpad_right);
            m.l = bit(Input::left_shoulder);
            m.r = bit(Input::right_shoulder);
            m.z = bit(Input::left_trigger) | bit(Input::right_trigger);
            m.trigger_threshold = 16000;
            m.trigger_left = {false, true};
            m.trigger_right = {false, true};
            m.main_stick = {Shape::radial, 8000, true, 32767.f, false, 72};
            m.c_stick = {Shape::radial, 8000, true, 32767.f, false, 59};
            return m;
        }();
        return m;
    }
    starlet::host::Controllers pads_{1, [](const char* line) {
                                         std::printf("%s\n", line);
                                         std::fflush(stdout);
                                     }};
    Uint32 heartbeat_ = 0;
    struct Press {
        Uint32 at, hold;
        std::uint16_t buttons;
        std::int8_t stick_x, stick_y, c_x, c_y;
        bool shot = false;
        bool fired = false;
    };
    std::vector<Press> script_;
    Uint32 start_ = 0;
};

// Development: TWW_AUDIO_STATS prints, every 5 s, the DMA blocks finished, those
// the game had not refilled in time (waits) and replayed (repeats), and how often
// the device queue ran dry.
class AudioStats {
public:
    void sample() {
        if (!enabled_) return;
        const Uint32 now = SDL_GetTicks();
        if (now - last_ < 5000) return;
        last_ = now;
        const auto ai = starlet::ai::stats();
        std::printf("audio: %us blocks +%llu waits +%llu repeats +%llu waited %llu ms device empty +%llu\n", now / 1000,
                    (unsigned long long)(ai.completions - ai_.completions), (unsigned long long)(ai.waits - ai_.waits),
                    (unsigned long long)(ai.repeats - ai_.repeats), (unsigned long long)((ai.wait_us - ai_.wait_us) / 1000),
                    (unsigned long long)(ai.output.underruns - ai_.output.underruns));
        std::fflush(stdout);
        ai_ = ai;
    }

private:
    bool enabled_ = std::getenv("TWW_AUDIO_STATS") != nullptr;
    Uint32 last_ = 0;
    starlet::ai::Stats ai_{};
};

// Development: TWW_PERF prints, every 10 s (TWW_PERF=N: every N s), the presented frame rate and the CPU time per presented
// frame of each thread that used more than 1 ms per frame (from /proc/self/task), with the process RSS.
class PerfStats {
public:
    void sample() {
        if (!enabled_) return;
        const Uint32 now = SDL_GetTicks();
        if (last_ == 0) {
            last_ = now;
            frames_ = presented_frames;
            read_threads(previous_);
            return;
        }
        if (now - last_ < period_ms_) return;
        const unsigned long frames = presented_frames - frames_;
        std::vector<Thread> current;
        read_threads(current);
        const double seconds = (now - last_) / 1000.0;
        std::string line;
        char item[96];
        for (const Thread& t : current) {
            unsigned long long before = 0;
            for (const Thread& p : previous_)
                if (p.tid == t.tid) before = p.ticks;
            const double ms = frames ? (t.ticks - before) * 1000.0 / ticks_per_second_ / frames : 0;
            if (ms < 1.0) continue;
            std::snprintf(item, sizeof item, " %s %.1f", t.name.c_str(), ms);
            line += item;
        }
        long rss_pages = 0;
        if (FILE* f = std::fopen("/proc/self/statm", "r")) {
            long size = 0;
            if (std::fscanf(f, "%ld %ld", &size, &rss_pages) != 2) rss_pages = 0;
            std::fclose(f);
        }
        std::printf("perf: %.1f fps, rss %ld MiB, CPU ms per frame:%s\n", frames / seconds, rss_pages * 4096 / 1048576,
                    line.c_str());
        std::fflush(stdout);
        last_ = now;
        frames_ = presented_frames;
        previous_ = current;
    }

private:
    struct Thread {
        long tid;
        std::string name;
        unsigned long long ticks;
    };
    static void read_threads(std::vector<Thread>& out) {
        out.clear();
        DIR* dir = opendir("/proc/self/task");
        if (!dir) return;
        while (dirent* entry = readdir(dir)) {
            if (entry->d_name[0] == '.') continue;
            char path[64], buffer[512];
            std::snprintf(path, sizeof path, "/proc/self/task/%s/stat", entry->d_name);
            FILE* f = std::fopen(path, "r");
            if (!f) continue;
            const size_t n = std::fread(buffer, 1, sizeof buffer - 1, f);
            std::fclose(f);
            buffer[n] = 0;
            char* open = std::strchr(buffer, '(');
            char* close = std::strrchr(buffer, ')');
            if (!open || !close) continue;
            unsigned long long user = 0, system = 0;
            if (std::sscanf(close + 2, "%*c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %llu %llu", &user, &system) != 2) continue;
            out.push_back({std::atol(entry->d_name), std::string(open + 1, close), user + system});
        }
        closedir(dir);
    }
    bool enabled_ = std::getenv("TWW_PERF") != nullptr;
    Uint32 period_ms_ = enabled_ && std::atoi(std::getenv("TWW_PERF")) > 1 ? Uint32(std::atoi(std::getenv("TWW_PERF"))) * 1000 : 10000;
    long ticks_per_second_ = sysconf(_SC_CLK_TCK);
    Uint32 last_ = 0;
    unsigned long frames_ = 0;
    std::vector<Thread> previous_;
};

// Development switches of the GPU thread: TWW_GPU_STATS (counters every 300 retraces),
// TWW_EFB_DUMP=R1,R2,... (the EFB at those retraces into TWW_CAPTURE_DIR; needs TWW_INLINE_GL),
// TWW_GX_TRACE=N and TWW_GX_TRACE_FROM=R (the state of N draws from retrace R on).
starlet::gx_fifo::Diagnostics gpu_diagnostics() {
    starlet::gx_fifo::Diagnostics d;
    d.stats = std::getenv("TWW_GPU_STATS") != nullptr;
    for (const char* p = std::getenv("TWW_EFB_DUMP"); p && *p;) {
        char* end = nullptr;
        const unsigned long value = std::strtoul(p, &end, 10);
        if (end == p) break;
        d.efb_dumps.push_back(unsigned(value));
        p = *end == ',' ? end + 1 : end;
    }
    if (const char* dir = std::getenv("TWW_CAPTURE_DIR")) d.capture_dir = dir;
    if (const char* n = std::getenv("TWW_GX_TRACE")) d.trace_draws = std::atoi(n);
    if (const char* r = std::getenv("TWW_GX_TRACE_FROM")) d.trace_from = unsigned(std::atoi(r));
    return d;
}

// The program list shipped beside the executable.
std::string shipped_program_list() {
    char path[4096];
    const auto size = readlink("/proc/self/exe", path, sizeof path - 1);
    if (size <= 0) return {};
    const std::string exe(path, static_cast<std::size_t>(size));
    return exe.substr(0, exe.rfind('/') + 1) + "programs.list";
}

// Builds the listed programs the cache lacks before the game starts, behind a
// progress bar (first launch, new lists, driver updates). A Mali link takes up to
// about a second; beside the running game it stalls the GL thread, the GPU thread
// waiting on it and the game's draw-done waits. Programs missing from every list
// then build in the background while their draws are skipped.
void prepare_programs(starlet::gx::GlesRenderer& renderer, const Display& display) {
    SDL_Window* const window = display.window;
    auto s = renderer.program_builder();
    while (s.running && !s.planned) {
        SDL_Delay(10);
        s = renderer.program_builder();
    }
    if (s.running && s.to_build) {
        const Uint32 started = SDL_GetTicks();
        std::printf("Preparing %zu shaders\n", s.to_build);
        std::fflush(stdout);
        int width = 0, height = 0;
        SDL_GL_GetDrawableSize(window, &width, &height);
        const int bar_width = width * 3 / 4, bar_height = std::max(height / 40, 4);
        const int x = (width - bar_width) / 2, y = (height - bar_height) / 2;
        SDL_GL_MakeCurrent(window, display.front());
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, width, height);
        for (; s.running && !s.lists_done; s = renderer.program_builder()) {
            starlet::host::poll_events(overlay::handle);
            if (starlet::host::quit_requested()) {
                std::printf("Exit requested by the frontend\n");
                starlet::host::exit_now(0);
            }
            const int done = static_cast<int>(std::int64_t(bar_width) * s.finished / s.to_build);
            glDisable(GL_SCISSOR_TEST);
            glClearColor(0, 0, 0, 1);
            glClear(GL_COLOR_BUFFER_BIT);
            glEnable(GL_SCISSOR_TEST);
            glScissor(x, y, bar_width, bar_height);
            glClearColor(0.25f, 0.25f, 0.25f, 1);
            glClear(GL_COLOR_BUFFER_BIT);
            if (done > 0) {
                glScissor(x, y, done, bar_height);
                glClearColor(1, 1, 1, 1);
                glClear(GL_COLOR_BUFFER_BIT);
            }
            glDisable(GL_SCISSOR_TEST);
            overlay::frame(width, height);
            SDL_GL_SwapWindow(window);
            SDL_Delay(30);
        }
        SDL_GL_MakeCurrent(window, display.gl);
        std::printf("Prepared %zu shaders in %.1f s (%zu failed)\n", s.built, (SDL_GetTicks() - started) / 1000.0, s.failed);
        std::fflush(stdout);
    }
    renderer.build_programs_in_background();
}

// A debugger breakpoint for the end of a timed run (thread backtraces of a hang).
__attribute__((noinline)) void run_time_over() { asm volatile(""); }

// An instrumented build (-fprofile-generate, for PGO) writes its profile at exit; the exits here
// end with _Exit, so they write it themselves. Other builds lack the symbol.
extern "C" int __llvm_profile_write_file(void) __attribute__((weak));
void write_instrumented_profile() {
    if (__llvm_profile_write_file) __llvm_profile_write_file();
}

// Development: TWW_PROFILE (Starlet's profiler) and TWW_FRAME_TRACE write into TWW_CAPTURE_DIR.
std::string capture_dir() {
    const char* dir = std::getenv("TWW_CAPTURE_DIR");
    return dir ? dir : "/tmp";
}
void start_profiler() {
    if (std::getenv("TWW_FRAME_TRACE")) starlet::gx_fifo::start_frame_trace();
    starlet::os::start_profiler("TWW");
}
void write_profile() {
    if (std::getenv("TWW_FRAME_TRACE")) starlet::gx_fifo::write_frame_trace((capture_dir() + "/tww-frames.txt").c_str());
    starlet::os::write_profile(capture_dir().c_str());
}

std::string argument(int argc, char** argv, int index, const char* fallback) {
    return index < argc ? argv[index] : fallback;
}

}

namespace tww::application {

int run_checked(int argc, char** argv, int (*guest_main)());

int run(int argc, char** argv, int (*guest_main)()) {
    try {
        return run_checked(argc, argv, guest_main);
    } catch (const std::exception& error) {
        // Threads still hold the renderer and the display: report and leave without
        // running their destructors.
        std::fprintf(stderr, "windwaker: %s\n", error.what());
        std::fflush(nullptr);
        std::_Exit(1);
    }
}

int run_checked(int argc, char** argv, int (*guest_main)()) {
    const std::string gamedata = argument(argc, argv, 1, "gamedata");
    const std::string saves = argument(argc, argv, 2, "saves");
    const std::string shadercache = argument(argc, argv, 3, "shadercache");
    // The arena goes first, before the GPU driver and SDL map anything low.
    tww::platform::check_sdk_layout();
    tww::platform::initialize_memory();
    Display display;
    // The frontend's SIGTERM: card writes in progress finish, then the process exits within 1 s.
    starlet::host::install_quit_signals();
    starlet::host::on_quit([] {
        starlet::card::finish_card_writes(std::chrono::milliseconds(400));
        overlay::save();
        write_instrumented_profile();
    });
    starlet::host::exit_after_quit(std::chrono::milliseconds(500));
    std::printf("GL renderer: %s, %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));
    SDL_GL_MakeCurrent(display.window, display.front());
    overlay::init();
    SDL_GL_MakeCurrent(display.window, display.gl);
    int width = 0, height = 0;
    SDL_GL_GetDrawableSize(display.window, &width, &height);
    drawable_width = width;
    drawable_height = height;
    std::printf("Display: %dx%d\n", width, height);

    starlet::gx::GlesLimits limits;
    // The frame is 640x480 (the game's EFB is 640x456 plus the copy rows below it).
    limits.efb.height = 480;
    limits.aspect_width = 4;
    limits.aspect_height = 3;
    limits.direct.shading = starlet::gx::DirectShading::fast;
    limits.direct.guard_band = starlet::gx::GuardBand::clip_to_viewport;
    limits.direct.fractional_viewport = starlet::gx::FractionalViewport::round;
    limits.direct.program_cache = shadercache;
    limits.direct.stamp_resident_copies = true;
    limits.direct.snapshot_scale = 1;
    limits.direct.unready_link_ms = 50;
    limits.direct.unready_link_interval_ms = 250;
    limits.direct.builder_policy.request_workers = 2;
    limits.direct.builder_policy.normal_priority = true;
    limits.direct.segment_bytes = 256 * 1024;
    // This device's own list first: what its player has already reached.
    limits.direct.program_lists = {shadercache + "/programs.list", shipped_program_list()};
    starlet::gx::GlesRenderer renderer(limits);
    prepare_programs(renderer, display);
    shared_captures();
    renderer.set_swap([&display] {
        overlay::frame(drawable_width, drawable_height);
        shared_captures().before_swap();
        SDL_GL_SwapWindow(display.window);
        ++presented_frames;
        starlet::gx_fifo::frame_event('W');
        starlet::os::profile_frame();
    });
    SDL_GL_MakeCurrent(display.window, nullptr);

    static starlet::gx_fifo::GlesBackend backend(renderer);
    starlet::gx_fifo::GpuSetup gpu;
    gpu.renderer = &backend;
    gpu.efb = limits.efb;
    gpu.flush_dirty_state = tww_gx_flush_dirty_state;
    gpu.diagnostics = gpu_diagnostics();
    // Development: TWW_INLINE_GL runs GL on the GPU thread itself instead of a submission thread.
    static const bool inline_gl = std::getenv("TWW_INLINE_GL") != nullptr;
    gpu.start = [&] {
        if (inline_gl) {
            SDL_GL_MakeCurrent(display.window, display.gl);
            renderer.adopt_thread();
            return;
        }
        renderer.adopt_thread();
        if (display.presenter)
            renderer.start_presentation(
                [&display] {
                    starlet::os::name_thread("tww-present");
                    SDL_GL_MakeCurrent(display.window, display.presenter);
                },
                [&display] {
                    overlay::shutdown();
                    SDL_GL_MakeCurrent(display.window, nullptr);
                });
        renderer.start_submission([] {},
                                  [&display] {
                                      starlet::os::name_thread("tww-gl");
                                      SDL_GL_MakeCurrent(display.presenter ? nullptr : display.window, display.gl);
                                  },
                                  [&display] {
                                      if (!display.presenter) overlay::shutdown();
                                      SDL_GL_MakeCurrent(display.window, nullptr);
                                  });
    };
    gpu.stop = [&renderer] {
        if (!inline_gl) renderer.stop_submission();
    };
    gpu.drawable_size = [](int& w, int& h) {
        w = drawable_width;
        h = drawable_height;
    };
    starlet::gx_fifo::start_gpu(gpu);

    starlet::dvd::initialize({{gamedata + "/sys", {gamedata + "/files"}}});
    tww::platform::load_assets(gamedata);
    tww::game::install_game_heap();
    starlet::card::initialize_cards(saves);
    // Development: TWW_AUDIO_CAPTURE records what the audio DMA plays to that WAV file,
    // TWW_GAME_LOG prints the game's OSReport text.
    if (const char* path = std::getenv("TWW_AUDIO_CAPTURE")) starlet::ai::set_capture(path);
    starlet::os::set_game_log(std::getenv("TWW_GAME_LOG") != nullptr);
    starlet::gx_fifo::set_video_presenter(starlet::gx_fifo::present);

    start_profiler();
    AudioStats audio_stats;
    PerfStats perf_stats;
    Controller controller;
    controller.sample();
    std::atomic<bool> game_returned{false};
    std::thread guest([&] {
        starlet::os::name_thread("tww-guest-main");
        starlet::os::run_main_thread(guest_main);
        game_returned = true;
    });
    guest.detach();
    // Development: TWW_RUN_SECONDS ends a timed run as the frontend would.
    const char* run_seconds = std::getenv("TWW_RUN_SECONDS");
    const Uint32 deadline = run_seconds ? SDL_GetTicks() + Uint32(std::atoi(run_seconds)) * 1000 : 0;
    // The session's shader misses, for tester logs: draws skipped while their program built,
    // and programs the GL thread linked itself (each a hitch of that link's length).
    auto summarize = [&renderer] {
        const auto s = renderer.stats().direct;
        std::printf("Shaders during play: %llu draws skipped while building, %llu linked on the GL thread (longest %llu ms)\n",
                    (unsigned long long)s.unready_draws, (unsigned long long)s.fallback_links,
                    (unsigned long long)s.fallback_link_max_ms);
    };
    while (!game_returned) {
        if (deadline && SDL_TICKS_PASSED(SDL_GetTicks(), deadline)) {
            std::printf("Run time over\n");
            summarize();
            run_time_over();
            write_profile();
            write_instrumented_profile();
            std::fflush(nullptr);
            std::_Exit(0);
        }
        starlet::host::poll_events(overlay::handle);
        if (starlet::host::quit_requested()) {
            std::printf("Exit requested by the frontend\n");
            summarize();
            write_profile();
            starlet::host::exit_now(0);
        }
        controller.sample();
        overlay::save_when_closed();
        audio_stats.sample();
        perf_stats.sample();
        SDL_Delay(4);
    }
    std::printf("The game's main() returned\n");
    return 0;
}

void report_target_fps(unsigned fps) { overlay::target_fps(fps); }

const char* build_id() { return starlet::os::build_id(); }

}
