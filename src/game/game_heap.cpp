// The game's operator new and delete over JKRHeap. Starlet owns the global forms and routes guest
// threads' allocations here once the game has a current heap (before that, and for host work, to
// the host allocator). Native operator new returns memory aligned for any type (16 bytes); the
// forms that name an alignment or a heap keep the game's.
#include "game/game_heap.hpp"

#include "starlet/os/host_allocation.hpp"

#include "JSystem/JKernel/JKRHeap.h"

#include <cstddef>
#include <cstdio>

namespace {
constexpr int native_alignment = __STDCPP_DEFAULT_NEW_ALIGNMENT__;

void* game_new(std::size_t size, int alignment, JKRHeap* heap) {
    if (heap == nullptr && JKRHeap::getCurrentHeap() == nullptr) return ::operator new(size);
    return JKRHeap::alloc(static_cast<u32>(size), alignment, heap);
}
}

namespace tww::game {

void install_game_heap() {
    starlet::os::GameHeap heap;
    heap.ready = [] { return JKRHeap::getCurrentHeap() != nullptr; };
    heap.allocate = [](std::size_t size) -> void* { return JKRHeap::alloc(static_cast<u32>(size), native_alignment, nullptr); };
    heap.release = [](void* pointer) { JKRHeap::free(pointer, nullptr); };
    starlet::os::set_game_heap(heap);
}

}

void* operator new(size_t size, int alignment) { return game_new(size, alignment, nullptr); }
void* operator new(size_t size, JKRHeap* heap, int alignment) { return game_new(size, alignment, heap); }
void* operator new[](size_t size, int alignment) { return game_new(size, alignment, nullptr); }
void* operator new[](size_t size, JKRHeap* heap, int alignment) { return game_new(size, alignment, heap); }

void JKRPcReportAllocFailure(JKRHeap* heap, u32 size, int alignment) {
    std::printf("JKRHeap: %u bytes (alignment %d) do not fit heap %p\n", size, alignment, static_cast<void*>(heap));
}
