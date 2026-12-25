// The part of Starlet's GX pipe that the tested code uses.
#pragma once
extern "C" void starlet_gx_host_order_array(const void* base, unsigned long bytes);
extern "C" void starlet_gx_release_array(const void* base);
