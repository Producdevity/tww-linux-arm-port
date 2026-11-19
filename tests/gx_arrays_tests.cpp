// Host-order array registrations (src/graphics/gx_arrays.cpp) against a recording GX pipe.
#include "dolphin/gx/GX.h"

#include <cstdio>
#include <string>
#include <vector>

extern "C" void tww_gx_set_array(int attr, const void* base, unsigned long bytes, unsigned char stride, int host_order);
extern "C" void tww_gx_arrays_frame_begin();

namespace {

std::vector<std::string> pipe;
int failures = 0;

std::string name(const void* base);
void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        for (const auto& e : pipe) std::fprintf(stderr, "  %s\n", e.c_str());
        ++failures;
    }
}

float pos_a[24], tex_a[16], nrm[6], pos_b[24];
std::string name(const void* base) {
    if (base == pos_a) return "pos_a";
    if (base == tex_a) return "tex_a";
    if (base == nrm) return "nrm";
    if (base == pos_b) return "pos_b";
    return "?";
}

bool registered(const void* base) {
    bool on = false;
    for (const auto& e : pipe) {
        if (e == "host " + name(base)) on = true;
        if (e == "release " + name(base)) on = false;
    }
    return on;
}

}  // namespace

extern "C" void GXSetArray(GXAttr attr, void* base, u8) { pipe.push_back("array " + std::to_string(attr) + " " + name(base)); }
extern "C" void starlet_gx_host_order_array(const void* base, unsigned long) { pipe.push_back("host " + name(base)); }
extern "C" void starlet_gx_release_array(const void* base) { pipe.push_back("release " + name(base)); }

int main() {
    // One game frame spans several retraces; a draw that sets its normals once and then positions
    // and texture coordinates per strip keeps all three as host order until it ends.
    tww_gx_arrays_frame_begin();
    tww_gx_set_array(GX_VA_NRM, nrm, sizeof nrm, 3, 1);
    tww_gx_set_array(GX_VA_POS, pos_a, sizeof pos_a, 12, 1);
    tww_gx_set_array(GX_VA_TEX0, tex_a, sizeof tex_a, 8, 1);
    tww_gx_set_array(GX_VA_POS, pos_b, sizeof pos_b, 12, 1);
    check(registered(nrm) && registered(pos_a) && registered(tex_a) && registered(pos_b),
          "arrays set within one frame stay host order");

    // A matrix array is read as host order by Starlet already.
    tww_gx_set_array(GX_POS_MTX_ARRAY, pos_a, sizeof pos_a, 48, 1);
    check(pipe.back() == "array 21 pos_a", "matrix arrays are not registered");

    // The next frame's first registration releases the last frame's before its own, in command order.
    tww_gx_arrays_frame_begin();
    const std::size_t mark = pipe.size();
    tww_gx_set_array(GX_VA_POS, pos_a, sizeof pos_a, 12, 1);
    check(!registered(nrm) && !registered(tex_a) && !registered(pos_b), "a later frame releases earlier registrations");
    check(registered(pos_a), "a later frame registers its own arrays");
    check(pipe.size() == mark + 6 && pipe[mark] == "array 9 pos_a" && pipe.back() == "host pos_a",
          "releases come between the array command and the new registration");

    // A frame without registrations releases nothing; big-endian arrays never register.
    tww_gx_arrays_frame_begin();
    tww_gx_set_array(GX_VA_TEX0, tex_a, sizeof tex_a, 8, 0);
    check(registered(pos_a) && pipe.back() == "array 13 tex_a", "big-endian arrays leave registrations alone");

    if (failures == 0) std::printf("gx_arrays: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
