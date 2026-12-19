#include "../../game/segment-pool.h"
#include <intrin.h>

namespace game_heap
{
static GameSegment *segments() { return game<GameSegment *>(0x563e68); }
static unsigned &limit() { return *game<unsigned *>(0x5643f0); }
static unsigned &smallCursor() { return *game<unsigned *>(0x5643ec); }
static unsigned &largeCursor() { return *game<unsigned *>(0x5643e8); }
static_assert(0x563e68 + capacity * sizeof(GameSegment) == 0x5643e8);
}

extern "C" P __cdecl GameAllocate(unsigned bytes)
{
    using namespace game_heap;
    if (!*game<int *>(0x53b020)) game<int(__cdecl *)()>(0x424414)();
    if (bytes <= threshold)
    {
        auto create = game<int(__cdecl *)(GameSegment *)>(0x423950);
        auto &cursor = bytes < 4096 ? smallCursor() : largeCursor();
        if (P result = reserve(segments(), limit(), cursor, bytes, create)) return result;
    }
    if (bytes > UINT_MAX - 3) return nullptr;
    auto handle = GlobalAlloc(GMEM_MOVEABLE, bytes + 3);
    if (!handle) return nullptr;
    P result = static_cast<P>(GlobalLock(handle));
    if (!result) GlobalFree(handle);
    return result;
}

extern "C" void __cdecl GameRelease(P data)
{
    using namespace game_heap;
    if (!data) return;
    // Legacy callers also pass automatic buffers from the game thread.
    if (data >= static_cast<P>(_AddressOfReturnAddress()) && data <= *game<P *>(0x53b014)) return;
    auto releaseFrom = [data](unsigned i) {
        if (i >= limit()) return false;
        auto &segment = segments()[i];
        if (data < reinterpret_cast<P>(segment.base) || data >= segment.end) return false;
        release(segment, data);
        return true;
    };
    if (releaseFrom(smallCursor()) || releaseFrom(largeCursor())) return;
    for (unsigned i = 0; i < limit(); ++i)
        if (releaseFrom(i)) return;
    if (auto handle = GlobalHandle(data))
    {
        GlobalUnlock(handle);
        GlobalFree(handle);
    }
}
