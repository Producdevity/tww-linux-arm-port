#include "platform/memory.hpp"

#include "starlet/os/game_memory.hpp"
#include "starlet/os/os_core.hpp"
#define STARLET_SDK_TYPES_ONLY
#include "starlet/sdk/os.h"

#include <sys/mman.h>

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>

namespace tww::platform {
namespace {

constexpr std::uintptr_t mem1_base = 0x80000000;
// The game's native heaps (system 32 MiB, archive and game heaps) exceed the console's 24 MiB. The
// system and archive heaps come first and stay inside the GX's 64 MiB copy and TLUT window.
constexpr std::size_t mem1_size = std::size_t{192} << 20;
// The console's low memory (boot block, OS globals, exception vectors) up to the first arena byte.
constexpr std::size_t low_memory_size = 0x4000;
constexpr std::size_t stack_pool_size = std::size_t{96} << 20;

}

void initialize_memory() {
    std::uintptr_t begin = 0, end = 0;
    starlet::os::image_range(begin, end);
    if (begin < mem1_base + mem1_size && end > mem1_base)
        throw std::runtime_error("the executable image overlaps the game's memory at 0x80000000");
    starlet::os::set_memory_map({mem1_base});
    std::uintptr_t alias_begin = 0, alias_end = 0;
    starlet::os::image_alias(alias_begin, alias_end);
    if (alias_begin != alias_end && alias_begin < mem1_base + mem1_size && alias_end > mem1_base)
        throw std::runtime_error("the executable image's physical addresses fall in the game's memory");
    void* low = starlet::os::map_fixed(mem1_base, low_memory_size, "MEM1 low memory");
    void* rest = mmap(reinterpret_cast<void*>(mem1_base + low_memory_size), mem1_size - low_memory_size,
                      PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (rest != reinterpret_cast<void*>(mem1_base + low_memory_size)) {
        if (rest != MAP_FAILED) munmap(rest, mem1_size - low_memory_size);
        throw std::runtime_error(std::string("cannot map MEM1 at 0x80004000: ") + std::strerror(errno));
    }
    starlet::os::set_arena(rest, mem1_size - low_memory_size);
    // JKRAram and the audio driver DMA into buffers on guest stacks, so the stacks are game memory too.
    const std::uintptr_t hints[] = {0x40000000, 0x48000000, 0x50000000, 0x58000000, 0x60000000};
    starlet::os::set_stack_pool(stack_pool_size, mem1_base, hints, sizeof hints / sizeof hints[0]);
    starlet::os::OsConfig config;
    std::memcpy(config.game_id, "GZLE01", 6);
    config.low_memory = low;
    starlet::os::initialize_os(config);
    // The game's MEM1 is the whole mapping: JAudio checks that the buffers it hands the DSP lie in it.
    starlet::os::boot_info_block()->memorySize = std::uint32_t(mem1_size);
}

}
