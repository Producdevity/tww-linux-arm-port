#pragma once

namespace tww::platform {

// MEM1 at 0x80000000 with a 192 MiB arena from 0x80004000, the executable image above it. Call before the GPU
// driver and SDL map anything.
void initialize_memory();

}
