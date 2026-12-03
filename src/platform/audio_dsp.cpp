// The console's audio DSP: Starlet's model of the game's JASystem microcode (starlet::dsp) behind
// the SDK's DSP calls, with starlet::os interrupts, starlet::ar's ARAM and the game's memory.
// JAudio's own DSP driver (dspproc.c, dsptask.c, osdsp.c, osdsp_task.c) talks to it; the audio
// interface that plays the mixed frames is starlet::ai.
//
// Development: TWW_DSP_RECORD=FILE records what the CPU hands the model, for Starlet's
// tools/dsp_replay; TWW_AUDIO_DUMP=SECONDS writes the first SECONDS (at most 600) of what the AI
// plays as TWW_CAPTURE_DIR/tww-audio.wav (32 kHz stereo PCM16); TWW_AUDIO_DSP_STATS=1 logs the
// model's CPU time every 10 s.
#include "starlet/ai/ai.hpp"
#include "starlet/ar/ar.hpp"
#include "starlet/dsp/microcode.hpp"
#include "starlet/dsp/recording.hpp"
#include "starlet/os/game_memory.hpp"
#include "starlet/os/guest_cpu.hpp"
#include "starlet/os/host_allocation.hpp"

#include "JSystem/JAudio/JASAiCtrl.h"
#include "JSystem/JAudio/osdsp_task.h"
#include "cos_dsp_extras.h"
#include "dolphin/dsp.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace {

using starlet::dsp::DmaData;

// The game's MEM1 (memory.cpp) as Starlet's physical addresses.
constexpr std::uint32_t kMainSize = 0x0C000000;
constexpr std::uint32_t kPhysicalMask = 0x3FFFFFFF;
constexpr std::uint32_t kResetLoad = 0x01000000;

// The DSP control register: the DSP, ARAM and AI interrupts (0x80, 0x20, 0x08) are acknowledged
// by writing 1; PIINT (0x2) interrupts the DSP.
constexpr u16 kControlAcknowledge = 0xA8;
constexpr u16 kControlCpuInterrupt = 0x2;

class Recording {
public:
    // Opened before the game runs, so the record holds every ARAM transfer.
    Recording() {
        const char* path = std::getenv("TWW_DSP_RECORD");
        if (!path) return;
        if (!recorder_.open(path)) {
            std::fprintf(stderr, "tww: TWW_DSP_RECORD: cannot write %s\n", path);
            return;
        }
        shadow_.assign(kMainSize, 0);
        starlet::ar::observe_writes([](std::uint32_t address, const std::uint8_t* data, std::uint32_t size) {
            starlet::os::host_allocation_scope host;
            instance().recorder_.aram_write(address, data, size);
        });
        std::atexit([] { instance().recorder_.close(); });
    }
    static Recording& instance();

    bool active() const { return recorder_.active(); }
    starlet::dsp::Recorder& recorder() { return recorder_; }

    // The console's boot ROM handshake and task upload, as the SDK's __DSP_boot_task performs it.
    void boot(const DSPTaskInfo& task, std::uint32_t hash, u16 control) {
        // Leaving reset, the DSP loads 4 KiB from 0x01000000 into its instruction memory.
        recorder_.main_access(kResetLoad, shadow_.data() + kResetLoad, 0x1000);
        for (u16 value : {0x0004, 0x08AC, 0x0805, 0x0844, 0x0864, 0x0854, 0x0954, 0x0954}) recorder_.control(value);
        recorder_.control(control);
        recorder_.mail_out(0x8071FEED, false);
        const std::uint32_t iram = physical(task.iram_mmem_addr);
        const std::uint32_t dram = physical(task.dram_mmem_addr);
        for (std::uint32_t mail : {0x80F3A001u, iram, 0x80F3A002u, std::uint32_t(task.iram_length), 0x80F3C002u,
                                   std::uint32_t(task.iram_addr), 0x80F3B002u, dram, 0x80F3D001u,
                                   std::uint32_t(task.dsp_init_vector)})
            recorder_.mail_in(mail);
        recorder_.main_access(iram, fill(iram, task.iram_length, DmaData::table), task.iram_length);
        recorder_.microcode(hash, iram, task.iram_length, u16(task.dsp_init_vector));
    }

    // Main memory as the DSP's DMA sees it, for the model's access at `address`.
    void read(std::uint32_t address, std::uint32_t bytes, DmaData data) {
        if (address + std::uint64_t(bytes) > kMainSize) return;
        recorder_.main_access(address, fill(address, bytes, data), bytes);
    }
    void write(std::uint32_t address, const std::uint16_t* words, std::uint32_t count, DmaData data) {
        if (address + std::uint64_t(count) * 2 > kMainSize) return;
        recorder_.main_access(address, fill(address, count * 2, data), count * 2);
        for (std::uint32_t i = 0; i < count; ++i) {
            shadow_[address + 2 * i] = std::uint8_t(words[i] >> 8);
            shadow_[address + 2 * i + 1] = std::uint8_t(words[i]);
        }
    }

    static std::uint32_t physical(const void* pointer) {
        return std::uint32_t(reinterpret_cast<std::uintptr_t>(pointer)) & kPhysicalMask;
    }

private:
    // DMA data in game memory is big-endian, except the mixed output the AI plays.
    const std::uint8_t* fill(std::uint32_t address, std::uint32_t bytes, DmaData data) {
        const auto* host = static_cast<const std::uint8_t*>(starlet::os::hardware_to_native(address, bytes));
        std::uint8_t* out = shadow_.data() + address;
        if (!host) return out;
        if (data != DmaData::output) {
            std::memcpy(out, host, bytes);
            return out;
        }
        for (std::uint32_t i = 0; i + 1 < bytes; i += 2) {
            std::uint16_t word;
            std::memcpy(&word, host + i, 2);
            out[i] = std::uint8_t(word >> 8);
            out[i + 1] = std::uint8_t(word);
        }
        return out;
    }

    starlet::dsp::Recorder recorder_{kMainSize};
    std::vector<std::uint8_t> shadow_;
};

Recording& Recording::instance() {
    static Recording* recording = new Recording();
    return *recording;
}
[[maybe_unused]] Recording& recording_at_startup = Recording::instance();

class Dsp final : public starlet::dsp::Host {
public:
    void boot(DSPTaskInfo* task) {
        starlet::os::host_allocation_scope host;
        const auto* iram = static_cast<const std::uint8_t*>(
            starlet::os::hardware_to_native(Recording::physical(task->iram_mmem_addr), task->iram_length));
        const std::uint32_t hash = iram ? starlet::dsp::microcode_hash(iram, task->iram_length) : 0;
        starlet::dsp::Options options;
        // A render thread: inline rendering on the guest thread cost about 1.3% of frames on the
        // H700. A recording needs every DMA between the mails that bound it.
        options.render_inline = Recording::instance().active();
        if (const char* stats = std::getenv("TWW_AUDIO_DSP_STATS")) options.verbosity = std::atoi(stats);
        // JAudio's audio thread queues one message per AI interrupt in a 16-entry queue; queued
        // interrupts after a long stall would fill it and drop the DSP's frame message.
        starlet::ai::latch_interrupts(true);
        if (Recording::instance().active()) Recording::instance().boot(*task, hash, control_);
        model_ = starlet::dsp::create_microcode(hash, *this, options);
        if (!model_) {
            std::fprintf(stderr, "tww: no DSP model for microcode %08x\n", hash);
            std::abort();
        }
        model_->start();
    }
    // The model and the recorder allocate on the calling guest thread: from malloc, not a game heap.
    void mail_to_dsp(std::uint32_t mail) {
        starlet::os::host_allocation_scope host;
        if (Recording::instance().active()) Recording::instance().recorder().mail_in(mail);
        if (model_) model_->mail(mail);
    }
    u16 control() const { return control_; }
    void write_control(u16 value) {
        starlet::os::host_allocation_scope host;
        if (Recording::instance().active()) Recording::instance().recorder().control(value);
        control_ = u16(value & ~(kControlAcknowledge | kControlCpuInterrupt));
        if ((value & kControlCpuInterrupt) && model_) model_->cpu_interrupt();
    }
    bool mail_waiting() {
        std::lock_guard<std::mutex> lock(mutex_);
        return !from_dsp_.empty();
    }
    // A mail with the interrupt raises it when it reaches the mailbox, after the CPU has read the
    // ones before it.
    std::uint32_t read_mail() {
        bool raise = false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (from_dsp_.empty()) return last_read_;
            last_read_ = from_dsp_.front().mail;
            from_dsp_.pop_front();
            raise = !from_dsp_.empty() && from_dsp_.front().interrupt;
        }
        if (raise) raise_cpu_interrupt();
        return last_read_;
    }

    void send_mail(std::uint32_t mail, bool interrupt) override {
        if (Recording::instance().active()) Recording::instance().recorder().mail_out(mail, interrupt);
        bool raise = false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            raise = interrupt && from_dsp_.empty();
            from_dsp_.push_back({mail, interrupt});
        }
        if (raise) raise_cpu_interrupt();
    }
    void raise_interrupt() override {
        if (Recording::instance().active()) Recording::instance().recorder().interrupt();
        raise_cpu_interrupt();
    }
    void post_interrupt() override { raise_interrupt(); }
    // Every DMA goes through read_main and write_main.
    std::uint8_t* main_memory(std::uint32_t, std::uint32_t) override { return nullptr; }
    bool read_main(std::uint32_t address, std::uint16_t* words, std::uint32_t count, DmaData data) override {
        address &= kPhysicalMask;
        const auto* host = static_cast<const std::uint8_t*>(starlet::os::hardware_to_native(address, count * 2));
        if (!host) return false;
        if (Recording::instance().active()) Recording::instance().read(address, count * 2, data);
        if (data == DmaData::output) {
            std::memcpy(words, host, count * 2);
        } else {
            for (std::uint32_t i = 0; i < count; ++i) words[i] = std::uint16_t(host[2 * i] << 8 | host[2 * i + 1]);
        }
        return true;
    }
    bool write_main(std::uint32_t address, const std::uint16_t* words, std::uint32_t count, DmaData data) override {
        address &= kPhysicalMask;
        auto* host = static_cast<std::uint8_t*>(starlet::os::hardware_to_native(address, count * 2));
        if (!host) return false;
        if (Recording::instance().active()) Recording::instance().write(address, words, count, data);
        if (data == DmaData::output) {
            std::memcpy(host, words, count * 2);
        } else {
            for (std::uint32_t i = 0; i < count; ++i) {
                host[2 * i] = std::uint8_t(words[i] >> 8);
                host[2 * i + 1] = std::uint8_t(words[i]);
            }
        }
        return true;
    }
    const std::uint8_t* aram() override { return starlet::ar::memory(); }
    void log(const char* line) override { std::fprintf(stderr, "tww: audio: %s\n", line); }

private:
    struct Mail {
        std::uint32_t mail;
        bool interrupt;
    };
    static void raise_cpu_interrupt() {
        starlet::os::raise_interrupt([] { __DSPHandler(0, nullptr); });
    }

    std::unique_ptr<starlet::dsp::Microcode> model_;
    std::mutex mutex_;
    std::deque<Mail> from_dsp_;
    std::uint32_t last_read_ = 0;
    // As the boot ROM leaves it: DSP, ARAM and AI interrupts unmasked.
    u16 control_ = 0x0950;
};

// Never destroyed: guest threads may still use it while the process exits.
Dsp& dsp = *new Dsp();

std::FILE* audio_dump = nullptr;
u32 audio_dump_frames = 0, audio_dump_limit = 0;

void write_le(std::FILE* file, u32 value, unsigned bytes) {
    for (unsigned i = 0; i < bytes; ++i) std::fputc(int(value >> (8 * i) & 0xFF), file);
}

void write_wav_header(std::FILE* file, u32 frames) {
    std::fseek(file, 0, SEEK_SET);
    std::fwrite("RIFF", 1, 4, file);
    write_le(file, 36 + frames * 4, 4);
    std::fwrite("WAVEfmt ", 1, 8, file);
    write_le(file, 16, 4);
    write_le(file, 1, 2);
    write_le(file, 2, 2);
    write_le(file, 32000, 4);
    write_le(file, 32000 * 4, 4);
    write_le(file, 4, 2);
    write_le(file, 16, 2);
    std::fwrite("data", 1, 4, file);
    write_le(file, frames * 4, 4);
    std::fseek(file, 0, SEEK_END);
}

// The DAC buffer interleaves the right channel first.
void dump_dac(s16* samples, u32 frames) {
    if (!audio_dump || !samples) return;
    starlet::os::host_allocation_scope host;
    frames = std::min(frames, audio_dump_limit - audio_dump_frames);
    for (u32 i = 0; i < frames; ++i) {
        write_le(audio_dump, u16(samples[2 * i + 1]), 2);
        write_le(audio_dump, u16(samples[2 * i]), 2);
    }
    audio_dump_frames += frames;
    write_wav_header(audio_dump, audio_dump_frames);
    std::fflush(audio_dump);
    if (audio_dump_frames == audio_dump_limit) {
        std::fclose(audio_dump);
        audio_dump = nullptr;
    }
}

void start_audio_dump() {
    const char* seconds = std::getenv("TWW_AUDIO_DUMP");
    const char* dir = std::getenv("TWW_CAPTURE_DIR");
    if (!seconds || !dir) return;
    starlet::os::host_allocation_scope host;
    audio_dump_limit = u32(std::clamp(std::atoi(seconds), 1, 600)) * 32000;
    const std::string path = std::string(dir) + "/tww-audio.wav";
    audio_dump = std::fopen(path.c_str(), "wb");
    if (!audio_dump) {
        std::fprintf(stderr, "tww: audio dump: cannot write %s\n", path.c_str());
        return;
    }
    write_wav_header(audio_dump, 0);
    JASystem::Kernel::dacCallbackFunc = dump_dac;
}

}

// The SDK's DSP calls (dsp.c, dsp_task.c). The game runs only the audio task, so there is no task
// switching.
DSPTaskInfo* __DSP_curr_task;
DSPTaskInfo* __DSP_first_task;
DSPTaskInfo* __DSP_last_task;

extern "C" {

void DSPInit(void) {}
u32 DSPCheckMailToDSP(void) { return 0; }
u32 DSPCheckMailFromDSP(void) { return dsp.mail_waiting() ? 1 : 0; }
u32 DSPReadMailFromDSP(void) { return dsp.read_mail(); }
void DSPSendMailToDSP(u32 mail) { dsp.mail_to_dsp(mail); }
void DSPAssertInt(void) { dsp.write_control(u16((dsp.control() & ~kControlAcknowledge) | kControlCpuInterrupt)); }
void __DSP_boot_task(DSPTaskInfo* task) {
    __DSP_curr_task = task;
    start_audio_dump();
    dsp.boot(task);
}
void __DSP_insert_task(DSPTaskInfo*) {}
void __DSP_exec_task(DSPTaskInfo*, DSPTaskInfo*) {}
void __DSP_remove_task(DSPTaskInfo*) {}

u16 COSDSPReadControlRegister(void) { return dsp.control(); }
void COSDSPWriteControlRegister(u16 value) { dsp.write_control(value); }

}
