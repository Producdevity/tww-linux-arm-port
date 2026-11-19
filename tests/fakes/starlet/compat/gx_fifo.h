// The part of Starlet's GX pipe that src/graphics/gx_arrays.cpp uses, for host tests.
#pragma once
extern "C" void starlet_gx_host_order_array(const void* base, unsigned long bytes);
extern "C" void starlet_gx_release_array(const void* base);
