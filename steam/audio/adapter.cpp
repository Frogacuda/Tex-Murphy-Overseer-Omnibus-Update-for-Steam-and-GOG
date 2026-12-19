#include "contracts.h"
#include "../game-abi.h"
#include "../game-addresses.h"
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
using gameAbi::Record;
using gameAbi::game;
using gameAbi::at;
// Existing game services called by the mixer adapter.
namespace audioEntry {
constexpr unsigned playbackLock = 0x5952e0;
constexpr unsigned initializeStream = 0x4f32ed;
constexpr unsigned releaseStream = 0x4f3377;
constexpr unsigned releaseRoom = 0x4f316b;
constexpr unsigned stop = 0x4f258e;
constexpr unsigned startSpeech = 0x4f2450;
constexpr unsigned startRoom = 0x4f23bd;
constexpr unsigned readWave = 0x4f3588;
constexpr unsigned findRoomSlot = 0x4f1eeb;
constexpr unsigned pause = 0x4f26ed;
constexpr unsigned resume = 0x4f27da;
}

#include "cue-layout.inl"

struct PlaybackLock
{
    CRITICAL_SECTION *lock;
    explicit PlaybackLock(Record mixer) : PlaybackLock(!mixer || reinterpret_cast<Session*>(mixer)->locked) {}
    explicit PlaybackLock(bool enabled) :
        lock(enabled ? game<CRITICAL_SECTION *>(audioEntry::playbackLock) : nullptr)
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
