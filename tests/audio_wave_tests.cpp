// Wave decoding against the game's own stream decoder (JAInter::StreamLib::__DecodeADPCM in
// JSystem/JAudio/JAIStreamMgr.cpp), which decodes the same 9-byte AFC frames on the CPU.
#include "platform/audio_wave.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace tww::platform;

namespace {

int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

// StreamLib::filter_table and table4; JAudio's DSPADPCM_FILTER holds the same pairs.
const std::int16_t filter_table[32] = {
    0x0000, 0x0000, 0x0800, 0x0000, 0x0000, 0x0800, 0x0400, 0x0400,
    0x1000, -0x800, 0x0E00, -0x600, 0x0C00, -0x400, 0x1200, -0xA00,
    0x1068, -0x8C8, 0x12C0, -0x8FC, 0x1400, -0xC00, 0x0800, -0x800,
    0x0400, -0x400, -0x400, 0x0400, -0x400, 0x0000, -0x800, 0x0000,
};
const std::int16_t table4[16] = {0, 1, 2, 3, 4, 5, 6, 7, -8, -7, -6, -5, -4, -3, -2, -1};

struct History {
    std::int16_t h1 = 0, h2 = 0;
};

// One channel's frame as __DecodeADPCM decodes it, s16 truncation included.
void stream_frame(const std::uint8_t*& source, History& h, std::vector<std::int16_t>& out) {
    const std::uint8_t control = *source++;
    const unsigned shift = control >> 4;
    const std::int16_t f1 = filter_table[(control & 15) * 2], f2 = filter_table[(control & 15) * 2 + 1];
    for (unsigned j = 0; j < 8; ++j) {
        const std::uint8_t packed = *source++;
        const auto a = std::int16_t((table4[packed >> 4] << shift) + ((f1 * h.h1 + f2 * h.h2) >> 11));
        h.h2 = a;
        const auto b = std::int16_t((table4[packed & 15] << shift) + ((f1 * h.h2 + f2 * h.h1) >> 11));
        h.h1 = b;
        out.push_back(a);
        out.push_back(b);
    }
}

std::uint32_t random_state = 0x2545F491;
std::uint8_t random_byte() {
    random_state = random_state * 1664525u + 1013904223u;
    return std::uint8_t(random_state >> 24);
}

// Stereo stream blocks (a left frame, then a right frame) with the given largest scale.
std::vector<std::uint8_t> stream_blocks(unsigned blocks, unsigned max_scale) {
    std::vector<std::uint8_t> data;
    for (unsigned i = 0; i < blocks * 2; ++i) {
        data.push_back(std::uint8_t((random_byte() % (max_scale + 1)) << 4 | (random_byte() & 15)));
        for (unsigned j = 0; j < 8; ++j) data.push_back(random_byte());
    }
    return data;
}

// The loop buffers the DSP plays: StreamLib stores each decoded sample with RES_S16, which on any
// host leaves the console's big-endian byte order in memory.
void stream_ring() {
    const auto data = stream_blocks(256, 15);
    std::vector<std::int16_t> left, right;
    History l, r;
    for (const std::uint8_t* s = data.data(); s < data.data() + data.size();) {
        stream_frame(s, l, left);
        stream_frame(s, r, right);
    }
    bool same = true;
    for (const auto& channel : {left, right}) {
        for (const std::int16_t sample : channel) {
            const std::uint8_t ring[2] = {std::uint8_t(std::uint16_t(sample) >> 8), std::uint8_t(sample)};
            same &= audio::stream_ring_sample(ring) == sample;
        }
    }
    check(same, "the DSP reads the stream ring's samples as StreamLib stored them");
    const std::uint8_t known[2] = {0x12, 0xFE};
    check(audio::stream_ring_sample(known) == 0x12FE, "the stream ring is big-endian");
}

// The DSP's AFC decoder matches StreamLib's on 4-bit frames that stay in range (the DSP
// saturates where StreamLib's s16 store wraps).
void afc_frames() {
    std::uint16_t coefficients[32];
    std::copy(std::begin(filter_table), std::end(filter_table), coefficients);
    const auto data = stream_blocks(512, 9);
    History reference;
    audio::AfcHistory history;
    unsigned compared = 0;
    bool same = true;
    for (const std::uint8_t* s = data.data(); s < data.data() + data.size(); s += 9) {
        const std::uint8_t* frame = s;
        std::vector<std::int16_t> expected;
        stream_frame(frame, reference, expected);
        std::int16_t samples[audio::afc_frame_samples];
        audio::decode_afc_frame(s, false, coefficients, history, samples);
        // A frame that clips is skipped, and both decoders restart after it.
        if (std::any_of(samples, samples + 16, [](std::int16_t v) { return v == 32767 || v == -32768; })) {
            reference = {};
            history = {};
            continue;
        }
        if (!std::equal(expected.begin(), expected.end(), samples)) {
            std::fprintf(stderr, "frame %u differs\n", compared);
            same = false;
        }
        ++compared;
    }
    check(same, "4-bit AFC frames decode as StreamLib decodes them");
    check(compared > 800, "most frames are compared");
}

}

int main() {
    stream_ring();
    afc_frames();
    if (failures) return 1;
    std::printf("audio wave tests passed\n");
    return 0;
}
