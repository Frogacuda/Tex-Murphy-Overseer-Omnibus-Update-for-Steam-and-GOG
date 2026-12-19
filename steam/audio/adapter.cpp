#include "contracts.h"
#include "sqsh.h"
#include "cues.h"
#include "../diagnostics.h"
#include <atomic>
#include <new>

namespace overseer
{
#include "environment.inl"
#include "channel.inl"
} // namespace overseer

// The client owns two decode buffers per voice. Serialize starts, stops and
// refills with the same recursive critical section used by its SQSH decoder.
// Never hold the output mutex across a call back into the client.
namespace overseer
{
using Record = unsigned char *;
template<class T> static T &field(Record p, size_t offset)
{
    return *reinterpret_cast<T *>(p + offset);
}
template<class T> static T client(unsigned address)
{
    return reinterpret_cast<T>(reinterpret_cast<Record>(GetModuleHandleW(nullptr)) + address - 0x400000);
}
struct PlaybackLock
{
    CRITICAL_SECTION *lock;
    explicit PlaybackLock(Record mixer) : PlaybackLock(!mixer || field<int>(mixer, 0x100)) {}
    explicit PlaybackLock(bool enabled) :
        lock(enabled ? client<CRITICAL_SECTION *>(0x5952e0) : nullptr)
    {
        if (lock)
            EnterCriticalSection(lock);
    }
    ~PlaybackLock()
    {
        if (lock)
            LeaveCriticalSection(lock);
    }
};
#include "packets.inl"
#include "prepare.inl"
#include "cue-controls.inl"
#include "refill.inl"
#include "session.inl"
} // namespace overseer
