// Vertex arrays the game fills with native numbers (SwitchWaker's host-order arrays: computed
// geometry and the converted asset tables). Starlet's GX reads a registered array as host order;
// registrations made during one retrace are released at the first registration of a later one, in
// command order, so memory freed and reused for big-endian data is read as such again.
#include "starlet/compat/gx_fifo.h"

#include <dolphin/gx/GX.h>
#include <dolphin/vi/vi.h>

#include <cstddef>

namespace {
struct Registration {
    const void* base;
    unsigned long bytes;
};
// Guest code calls this; a fixed table keeps the game heap out of it.
Registration registered[4096];
std::size_t count = 0;
u32 epoch = ~0u;
}

extern "C" void tww_gx_host_array(const void* base, unsigned long bytes) {
    if (!base || !bytes) return;
    const u32 now = VIGetRetraceCount();
    constexpr std::size_t capacity = sizeof registered / sizeof registered[0];
    if (now != epoch || count == capacity) {
        for (std::size_t i = 0; i < count; ++i) starlet_gx_release_array(registered[i].base);
        count = 0;
        epoch = now;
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
