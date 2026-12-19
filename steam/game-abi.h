#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstddef>

// Shared by host adapters only. The game owns these records and their
// callbacks. Never retain a field reference beyond its owner's lifetime.
namespace gameAbi {
static_assert(sizeof(void*) == 4, "Game records use Win32 pointers");
using Record = unsigned char*;
constexpr unsigned preferredBase = 0x400000;

template<class T> inline T& at(void* record, std::size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<Record>(record) + offset);
}
template<class T> inline T game(unsigned address)
{
    auto base = reinterpret_cast<Record>(GetModuleHandleW(nullptr));
    return reinterpret_cast<T>(base + (address - preferredBase));
}
inline Record& slot(unsigned address)
{
    return *game<Record*>(address);
}
template<class Result, class... Args>
using Method = Result (__thiscall *)(Record, Args...);
}
