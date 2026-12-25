// The hooks SwitchWaker's game tree calls. Its run harness and Aurora frame work have nothing to do
// here, and the hardware paths it replaced for Aurora go back to the console's, which Starlet models.
#include "application/host_app.hpp"
#include "game/player_options.hpp"
#include "d/dolzel.h" // IWYU pragma: keep
#include "pc/game_hooks.h"
#include "pc/pc_aspect.h"
#include "pc/pc_controls.h"
#include "pc/pc_dynres.h"
#include "pc/pc_gpu_opts.h"
#include "pc/pc_harness.h"
#include "pc/pc_qol.h"
#include "dolphin/gx/GX.h"
#include <cstdio>
#include "dolphin/os/OS.h"
#include "m_Do/m_Do_lib.h"

#include <string.h>

// ---- Options: the console's game ------------------------------------------------------------

int pc_qol(PcQol which) {
    switch (which) {
    case PC_QOL_INSTANT_TEXT: return tww::options::fast_text;
    case PC_QOL_NO_SONG_REPLAY: return tww::options::skip_song_replays;
    case PC_QOL_FAST_BLOCKS:
    case PC_QOL_FAST_GRAPPLE:
    case PC_QOL_FAST_CLIMB: return tww::options::faster_actions;
    case PC_QOL_SAIL: return tww::options::swift_sail ? PC_QOL_SAIL_SWIFT : 0;
    default: return 0;
    }
}
int pc_qol_fast_sail(void) { return pc_qol(PC_QOL_SAIL); }
int pc_aspect(void) { return 0; }
float pc_aspect_ratio(void) { return 4.0f / 3.0f; }
float pc_aspect_t(void) { return 0.0f; }
int pc_camera_override(float*, float*) { return 0; }
int pc_camera_shake(void) { return 1; }

// ---- The right stick's camera directions (player_options.hpp) --------------------------------
// The free camera (dCamera_c::manualCamera) orbits towards the C stick, so pushing right turns the
// view left; its tilt already looks up on up. pc_camera_invert_* flip the stick from the console's
// directions, so a modern horizontal axis is the console's inverted.
int pc_camera_invert_x(void) { return tww::options::camera_invert_x ? 0 : 1; }
int pc_camera_invert_y(void) { return tww::options::camera_invert_y ? 1 : 0; }
// pc_aim_invert_y flips both sticks; the right one follows the camera options, so flip it back.
int pc_aim_right_stick(void) { return 1; }
int pc_aim_invert_y(void) { return tww::options::aim_invert_y; }
void tww_camera_aim_cstick(f32* x, f32* y) {
    if (tww::options::camera_invert_x) *x = -*x;
    if (tww::options::camera_invert_y == tww::options::aim_invert_y) *y = -*y;
}
void pc_aim_gyro_reset(void) {}
int pc_aim_gyro_turn(int, float*, float*) { return 0; }
int pc_dof_enabled(void) { return 1; }
int pc_heat_haze_hidden(unsigned short) { return 0; }
void pc_dynres_3d_begin(void) {}
void pc_dynres_3d_end(void) {}

// ---- 60 fps interpolation, off: every value is this frame's ---------------------------------

unsigned char pc_fps60_blur_rate(unsigned char rate, const float m[3][4], float out[3][4]) {
    memcpy(out, m, sizeof(float) * 12);
    return rate;
}
void pc_fps60_camera_drawn(view_class*) {}
void pc_fps60_camera_reset(void) {}
const float* pc_fps60_line_positions(const void*, int, const float* cur, const float*, unsigned int) { return cur; }
void pc_fps60_model_init(J3DModel*) {}
void pc_fps60_model_viewcalc(J3DModel*) {}
void pc_fps60_models_draw_begin(void) {}
void pc_fps60_models_draw_end(void) {}
int pc_fps60_models_skin_delta(J3DModel*, float[3][4]) { return 0; }
void pc_fps60_packet_mtx(const void*, const float m[3][4], float out[3][4]) { memcpy(out, m, sizeof(float) * 12); }
const float* pc_fps60_paint_floats(const void*, const float* cur, unsigned int) { return cur; }
void pc_fps60_paint_prepare(view_class*) {}
void pc_fps60_painting(int) {}
int pc_fps60_particles_emitter_begin(JPABaseEmitter*) { return 0; }
void pc_fps60_particles_emitter_end(JPABaseEmitter*) {}
void pc_fps60_particles_emitter_turn(JPABaseEmitter*, float[3]) {}
void pc_fps60_particles_register(JPAEmitterManager*, JPABaseParticle*, unsigned int, JPABaseEmitter*, unsigned int) {}
float pc_fps60_particles_strip_shift(JPABaseEmitter*) { return 0.0f; }
float pc_fps60_sea_t(void) { return 0.0f; }
void pc_fps60_sky_begin(void) {}
void pc_fps60_sky_end(void) {}
void pc_fps60_view_begin(view_class*) {}
void pc_fps60_view_end(void) {}

// ---- Frame: one paint per game frame, paced by the VI as on the console ------------------------

void pc_frame_begin(void) { tww_gx_arrays_frame_begin(); }
void pc_frame_end(void) {}
extern "C" void pc_frame_draw_end(void) {}
extern "C" int pc_frame_split(void) { return 0; }
extern "C" void pc_paint_extra_begin(void) {}
extern "C" void pc_paint_extra_end(void) {}
extern "C" int pc_paint_is_extra(void) { return 0; }
void pc_perf_begin(int) {}
void pc_perf_end(int) {}
void pc_wait_for_tick(unsigned int, unsigned short) {}

// waitForTick's arguments are the game's own pacing: a tick length, or retraces of the 59.94 Hz VI
// when the tick length is 0 (JFWDisplay::setTickRate / setFrameRate).
void tww_report_frame_rate(u32 tick_rate, u16 retraces) {
    unsigned fps = 0;
    if (tick_rate != 0) {
        if (OS_TIMER_CLOCK != 0) fps = static_cast<unsigned>((OS_TIMER_CLOCK + tick_rate / 2) / tick_rate);
    } else {
        fps = 60 / (retraces == 0 ? 1 : retraces);
    }
    if (fps != 0) tww::application::report_target_fps(fps);
}

// ---- Run harness: milestones, traces and scripted input belong to SwitchWaker's test runs ------

void pc_heaps_created(void) {}
void pc_copydate_loaded(int, const char*) {}
void pc_opening_scene_called(void) {}
void pc_stage_created(const char*, int, int, int) {}
void pc_title_drawn(void) {}
void pc_name_scene_drawn(int, int, int) {}
void pc_play_draw(void) {}
void pc_play_stage_started(const char*, int, int, int) {}
void pc_trace_resource(const char*, int) {}
void pc_trace_scene(int) {}
void pc_pad_feed(void) {}
void pc_pad_read_done(void) {}
void pc_vibration_guard(int) {}
bool pc_mail_sort_start() { return false; }
bool pc_mail_sort_throw() { return false; }
void pc_mail_sort_merged(J3DMatPacket*, J3DMatPacket*) {}
void pc_snap_judged(int, const dSnap_RegistObjElm*, int) {}
bool pc_logo_dvd_synced(dScnLogo_c*) { return false; }
void pc_logo_scene_created_hook() {}
void pc_gpu_group(const char*) {}
void pc_gpu_group_packet(const void*) {}
int pc_gpu_groups_level = 0;

// ---- Hardware paths SwitchWaker replaced for Aurora ------------------------------------------

// The cloud shadows and mist: drawn into the EFB as on the console.
void pc_kyr_draw_mist(PcFnRef drawSprites) { drawSprites(); }

// The Picto Box: the EFB is read where the console reads it (Starlet's GXPeekARGB).
u32 pc_efb_peek_argb(u16 x, u16 y) {
    u32 color = 0;
    GXPeekARGB(x, y, &color);
    return color;
}
void pc_efb_peek_request(u16, u16, u16, u16, void (*done)()) { done(); }

// The capture's texture copy is in memory once the copy ran (Starlet writes copies the CPU reads).
bool pc_gph_capture_ready(void*, u32, u32, int) { return true; }

// The static material lists of the packets (grass, trees, flowers...) come from main.dol with the
// texture addresses of the console's memory; their texture is in this executable. The list's
// image registers (SETIMAGE3, BP 0x94-0x97 and 0xB4-0xB7) are pointed at it, as the console's
// list names its own copy, before the list runs.
void mDoLib_loadDLTexImage(const void* dl, u32 size, const void* image) {
    const u32 address = OSCachedToPhysical(image) >> 5;
    u8* p = (u8*)dl;
    u8* end = p + size;
    bool changed = false;
    while (p < end) {
        const u8 cmd = *p;
        if (cmd == GX_NOP || cmd == 0x48) {
            p += 1;
        } else if (cmd == GX_LOAD_BP_REG) {
            if (end - p < 5)
                break;
            const u8 reg = p[1];
            if ((reg >= 0x94 && reg <= 0x97) || (reg >= 0xB4 && reg <= 0xB7)) {
                const u32 value = ((u32)p[2] << 16) | ((u32)p[3] << 8) | p[4];
                if (value != address) {
                    p[2] = (u8)(address >> 16);
                    p[3] = (u8)(address >> 8);
                    p[4] = (u8)address;
                    changed = true;
                }
            }
            p += 5;
        } else if (cmd == GX_LOAD_CP_REG) {
            p += 6;
        } else if (cmd == GX_LOAD_XF_REG) {
            if (end - p < 5)
                break;
            const u32 num = (((u32)p[1] << 8) | p[2]) + 1;
            p += 5 + 4 * num;
        } else if (cmd == 0x20 || cmd == 0x28 || cmd == 0x30 || cmd == 0x38) {
            p += 5;
        } else {
            break;
        }
    }
    if (changed)
        DCStoreRange((void*)dl, size);
}

// Testers send log.txt: it names each function the decompilation leaves empty that the game reached.
extern "C" void tww_empty_function_reached(const char* label) {
    std::fprintf(stderr, "Empty function reached: %s\n", label);
    std::fflush(stderr);
}
