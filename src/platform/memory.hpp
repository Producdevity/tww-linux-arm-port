#pragma once

namespace tww::platform {

// The Wind Waker's memory on starlet::os: game memory at the console's addresses (window base
// 0x80000000), MEM1's low memory and a 192 MiB arena from 0x80004000, the executable image linked
// above it, guest stacks from a pool. Then the console's boot state for GZLE01. Call first,
// before the GPU driver and SDL map anything.
void initialize_memory();

}
