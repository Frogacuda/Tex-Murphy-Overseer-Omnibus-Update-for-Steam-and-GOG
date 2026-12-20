#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstddef>
#include <intrin.h>

// Shared by host adapters only. The game owns these records and their
// callbacks. Never retain a field reference beyond its owner's lifetime.
namespace gameAbi {
static_assert(sizeof(void*) == 4, "Game records use Win32 pointers");
using Record = unsigned char*;
// The numeric keys in game adapters are identifiers, never process addresses.
// Storage and callbacks are resolved by LINK, including pointers inside tables.
struct Callback { unsigned id; Record entry; };
extern "C" {
    extern unsigned char gameConstants[], gameState[];
    extern const Callback gameCallbacks[];
    extern const unsigned gameCallbackCount;
}
inline unsigned canvasWidth=800;
inline Record lookup(unsigned id)
{
    if (id>=0x539000 && id<0x599000) return gameState+(id-0x539000);
    if (id>=0x52a000 && id<0x533a40) return gameConstants+(id-0x52a000);
    unsigned lo=0, hi=gameCallbackCount;
    while (lo<hi) {
        unsigned mid=lo+(hi-lo)/2;
        const auto &item=gameCallbacks[mid];
        if (item.id==id) return item.entry;
        if (item.id<id) lo=mid+1;
        else hi=mid;
    }
    __fastfail(FAST_FAIL_INVALID_ARG);
    __assume(0);
}

template<class T> inline T& at(void* record, std::size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<Record>(record) + offset);
}
template<class T> inline T game(unsigned address)
{
    return reinterpret_cast<T>(lookup(address));
}
inline Record& slot(unsigned address)
{
    return *game<Record*>(address);
}
template<class Result, class... Args>
using Method = Result (__thiscall *)(Record, Args...);
}
