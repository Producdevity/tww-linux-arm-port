// SDK calls with no Starlet module behind them.
#include "dolphin/ai/ai.h"
#include "dolphin/base/PPCArch.h"
#include "dolphin/dvd/dvd.h"
#include "dolphin/gba/GBA.h"
#include "dolphin/gx/GXPerf.h"
#include "dolphin/mtx/quat.h"
#include "dolphin/os/OS.h"
#include "dolphin/si/SIBios.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace {
bool stream_reported = false;
void report_stream(const char* call) {
    if (stream_reported) return;
    stream_reported = true;
    std::printf("Audio: %s: disc audio streaming is not implemented; the stream stays silent\n", call);
}
}

extern "C" {

// The disc is always present: the game reads it from gamedata/.
int DVDCheckDisk(void) { return 1; }

void PPCHalt(void) {
    std::fprintf(stderr, "windwaker: the game halted the CPU (PPCHalt)\n");
    std::fflush(nullptr);
    std::abort();
}

void* OSAllocFromArenaLo(u32 size, s32 alignment) {
    const std::uintptr_t align = std::uintptr_t(alignment > 0 ? alignment : 1);
    const std::uintptr_t start = (reinterpret_cast<std::uintptr_t>(OSGetArenaLo()) + align - 1) / align * align;
    OSSetArenaLo(reinterpret_cast<void*>((start + size + align - 1) / align * align));
    return reinterpret_cast<void*>(start);
}

void C_QUATInverse(const Quaternion* src, Quaternion* inv);
void PSQUATInverse(const Quaternion* src, Quaternion* inv) { C_QUATInverse(src, inv); }

// The GPU's performance counters, which Starlet does not model: they count nothing.
void GXSetGPMetric(GXPerf0, GXPerf1) {}
void GXClearGPMetric(void) {}
void GXReadXfRasMetric(u32* xf_wait_in, u32* xf_wait_out, u32* ras_busy, u32* clocks) {
    *xf_wait_in = *xf_wait_out = *ras_busy = *clocks = 0;
}

// The serial and Game Boy Advance link: a GameCube controller in port 1 and no Game Boy Advance
// (the Tingle Tuner asks for one).
u32 SIProbe(s32 chan) { return chan == 0 ? SI_GC_CONTROLLER : SI_ERROR_NO_RESPONSE; }
void GBAInit(void) {}
s32 GBAGetStatus(s32, u8*) { return GBA_NOT_READY; }
s32 GBAReset(s32, u8*) { return GBA_NOT_READY; }
s32 GBAGetProcessStatus(s32, u8*) { return GBA_NOT_READY; }
s32 GBARead(s32, u8*, u8*) { return GBA_NOT_READY; }
s32 GBAWrite(s32, u8*, u8*) { return GBA_NOT_READY; }
s32 GBAJoyBoot(s32, s32, s32, u8*, s32, u8*) { return GBA_NOT_READY; }

// Disc audio streaming (DTK, JASHardStream): the USA disc's music streams are AFC files the DSP
// plays from ARAM instead. A request is refused, as a drive without the stream's data would.
BOOL DVDPrepareStreamAsync(DVDFileInfo*, u32, u32, DVDCallback) {
    report_stream("DVDPrepareStreamAsync");
    return FALSE;
}
BOOL DVDCancelStreamAsync(DVDCommandBlock*, DVDCBCallback) { return FALSE; }
BOOL DVDStopStreamAtEndAsync(DVDCommandBlock*, DVDCBCallback) { return FALSE; }
BOOL DVDGetStreamPlayAddrAsync(DVDCommandBlock*, DVDCBCallback) { return FALSE; }
void AISetStreamSampleRate(u32) {}
void AIResetStreamSampleCount(void) {}

}
