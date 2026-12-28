// Starlet reads a registered array in host order. A registration ends at the first one of a later game frame,
// so memory reused for big-endian data is read as such again. A retrace can fall between the calls of one
// draw, so it cannot bound a registration.
#include "starlet/compat/gx_fifo.h"

#include <dolphin/gx/GX.h>

#include <cstddef>
#include <cstdio>

namespace {
struct Registration {
    const void* base;
    unsigned long bytes;
};
// A fixed table keeps guest code off the game heap.
Registration registered[4096];
std::size_t count = 0;
unsigned long frame = 0;
unsigned long epoch = ~0ul;
}

extern "C" void tww_gx_arrays_frame_begin() { ++frame; }

extern "C" void tww_gx_host_array(const void* base, unsigned long bytes) {
    if (!base || !bytes) return;
    constexpr std::size_t capacity = sizeof registered / sizeof registered[0];
    if (count == capacity && epoch == frame) {
        static bool reported = false;
        if (!reported) {
            reported = true;
            std::fprintf(stderr,
                         "gx: over %zu host-order vertex arrays in one frame; earlier ones read as big-endian\n",
                         capacity);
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

// Starlet already reads indexed XF loads (GX_POS_MTX_ARRAY and up) in host order.
extern "C" void tww_gx_set_array(int attr, const void* base, unsigned long bytes, unsigned char stride,
                                 int host_order) {
    GXSetArray(GXAttr(attr), const_cast<void*>(base), stride);
    if (host_order && attr < GX_POS_MTX_ARRAY) tww_gx_host_array(base, bytes);
}
