// Vertex arrays the game fills with native numbers (SwitchWaker's host-order arrays: computed
// geometry and the converted asset tables). Starlet's GX reads a registered array as host order;
// registrations made during one game frame are released at the first registration of a later one,
// in command order, so memory freed and reused for big-endian data is read as such again. A draw
// sets its arrays one call after another and may reuse one set earlier in the frame, so a frame,
// not a retrace (which can fall between those calls), bounds a registration.
#include "starlet/compat/gx_fifo.h"

#include <dolphin/gx/GX.h>

#include <cstddef>
#include <cstdio>

namespace {
struct Registration {
    const void* base;
    unsigned long bytes;
};
// Guest code calls this; a fixed table keeps the game heap out of it.
Registration registered[4096];
std::size_t count = 0;
unsigned long frame = 0;
unsigned long epoch = ~0ul;
}

// The game's main loop, at the start of each game frame (pc_frame_begin).
extern "C" void tww_gx_arrays_frame_begin() { ++frame; }

extern "C" void tww_gx_host_array(const void* base, unsigned long bytes) {
    if (!base || !bytes) return;
    constexpr std::size_t capacity = sizeof registered / sizeof registered[0];
    if (count == capacity && epoch == frame) {
        static bool reported = false;
        if (!reported) {
            reported = true;
            std::fprintf(stderr, "gx: over %zu host-order vertex arrays in one frame; earlier ones read as big-endian\n", capacity);
        }
    }
    if (frame != epoch || count == capacity) {
        for (std::size_t i = 0; i < count; ++i) starlet_gx_release_array(registered[i].base);
        count = 0;
        epoch = frame;
    }
    for (std::size_t i = 0; i < count; ++i) {
        if (registered[i].base != base) continue;
        if (registered[i].bytes >= bytes) return;
        starlet_gx_release_array(base);
        registered[i].bytes = bytes;
        starlet_gx_host_order_array(base, bytes);
        return;
    }
    registered[count++] = {base, bytes};
    starlet_gx_host_order_array(base, bytes);
}

// The matrix and light arrays (GX_POS_MTX_ARRAY and up) feed indexed XF loads, which Starlet reads
// as host order already; only vertex attribute arrays are registered.
extern "C" void tww_gx_set_array(int attr, const void* base, unsigned long bytes, unsigned char stride, int host_order) {
    GXSetArray(GXAttr(attr), const_cast<void*>(base), stride);
    if (host_order && attr < GX_POS_MTX_ARRAY) tww_gx_host_array(base, bytes);
}
