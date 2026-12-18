// Private x86 adapter for Overseer's own music calls. No legacy library is loaded.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <process.h>
#include <mutex>
#include <chrono>
#include <cstdio>
#include "score.h"
#include "devices.h"
#include "recorded.h"
static_assert(sizeof(void *) == 4);
using namespace score;
using Clock = std::chrono::steady_clock;
using Trigger = int(__cdecl *)(unsigned, unsigned, unsigned);
namespace
{
std::mutex gate;
HMIDIOUT port = nullptr;
HANDLE worker = nullptr, wake = nullptr;
bool quit = false, playing = false, paused = false, inactive = false;
unsigned level = 100, vol[16], failures = 0;
size_t cursor = 0;
Clock::time_point epoch, freeze;
Trigger trigger = nullptr;
Song song;
recorded::Stream stream;
bool preferRecording = false;
void log(const char *what, unsigned value)
{
    char path[MAX_PATH];
    DWORD n = GetEnvironmentVariableA("OVERSEER_MIDI_LOG", path, sizeof(path));
    if (!n || n >= sizeof(path))
        return;
    FILE *f = nullptr;
    if (!fopen_s(&f, path, "a"))
    {
        fprintf(f, "%llu %s %u\n", GetTickCount64(), what, value);
        fclose(f);
    }
}
void send(unsigned msg)
{
    if (port && midiOutShortMsg(port, msg) != MMSYSERR_NOERROR)
        ++failures;
}
void volume(unsigned ch)
{
    send(0x7b0 | ch | (((vol[ch] * level + 63) / 127) << 16));
}
void silence()
{
    if (port)
        for (unsigned ch = 0; ch < 16; ++ch)
        {
            send(0x40b0 | ch);
            send(0x78b0 | ch);
        }
}
void reset()
{
    if (port)
        midiOutReset(port);
    for (unsigned ch = 0; ch < 16; ++ch)
    {
        vol[ch] = 100;
        send(0x79b0 | ch);
        send(0xc0 | ch);
        volume(ch);
    }
}
void event(unsigned msg)
{
    if (msg & 0x1000000)
    {
        if (trigger)
            trigger(1, 1, msg & 127);
        return;
    }
    unsigned ch = msg & 15;
    if ((msg & 0xfff0) == 0x7b0)
    {
        vol[ch] = msg >> 16;
        volume(ch);
    }
    else
    {
        send(msg);
        if ((msg & 0xfff0) == 0x79b0)
            volume(ch);
    }
}
void stop()
{
    stream.close();
    playing = paused = false;
    cursor = 0;
    silence();
    if (wake)
        SetEvent(wake);
}
bool open(bool fallback = false)
{
    if (port)
        return true;
    auto list = outputs::enumerate(!fallback);
    int selected = outputs::choose(list, outputs::preference().c_str());
    if (selected < 0)
        return true; // Keep song timing and triggers running silently.
    UINT device = list[selected].port;
    if (device == outputs::recordedPort)
    {
        preferRecording = true;
        return true;
    }
    MMRESULT rc = midiOutOpen(&port, device, 0, 0, CALLBACK_NULL);
    if (rc && device != MIDI_MAPPER)
    {
        device = MIDI_MAPPER;
        rc = midiOutOpen(&port, device, 0, 0, CALLBACK_NULL);
    }
    log("midiOutOpen", rc);
    if (rc)
    {
        port = nullptr;
        return true;
    }
    log("device", device);
    return true;
}
void closePort()
{
    stop();
    preferRecording = false;
    if (port)
    {
        midiOutReset(port);
        midiOutClose(port);
        port = nullptr;
    }
}
// A failed stream resumes on a real MIDI device at the current score
// position. Do not replay triggers that the game already processed.
void restoreControllers()
{
    for (size_t i = 0; i < cursor; ++i)
    {
        unsigned m = song.events[i].msg;
        if (m < 0x1000000 && (m & 0xf0) >= 0xb0) event(m);
    }
}
using Tick = std::chrono::duration<int64_t, std::ratio<1, ticksPerSecond>>;
auto offset(unsigned ticks)
{
    return std::chrono::duration_cast<Clock::duration>(Tick(ticks));
}
void fallbackAt(unsigned frame)
{
    log("recording fallback", frame);
    stream.close();
    open(true);
    reset();
    restoreControllers();
    epoch = ((paused || inactive) ? freeze : Clock::now()) - offset(frame / recorded::perTick);
}
unsigned __stdcall run(void *)
try
{
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    for (;;)
    {
        DWORD delay = INFINITE;
        {
            std::lock_guard<std::mutex> lock(gate);
            if (quit)
                return 0;
            if (playing && !paused && !inactive)
            {
                if (stream && !stream.pump(level))
                    fallbackAt(stream.position());
                while (cursor < song.events.size())
                {
                    auto e = song.events[cursor];
                    if (stream)
                    {
                        if (e.tick * recorded::perTick > stream.position())
                        {
                            delay = stream.pending() ? 5 : 30; // The shared mixer signals completed blocks.
                            break;
                        }
                        ++cursor;
                        if (e.msg & 0x1000000) event(e.msg);
                        continue;
                    }
                    auto left = epoch + offset(e.tick) - Clock::now();
                    if (left > Clock::duration::zero())
                    {
                        delay = DWORD(std::chrono::ceil<std::chrono::milliseconds>(left).count());
                        break;
                    }
                    ++cursor;
                    event(e.msg);
                }
                if (cursor == song.events.size())
                    stop();
            }
        }
        WaitForSingleObject(wake, delay);
    }
}
OV_FAILURE(0)
// The game's song descriptor supplies a pointer without a size. Restrict
// reads to the known unpacked lengths identified by the last track offset.
} // namespace
#define API extern "C" unsigned __stdcall
#define LOCK std::lock_guard<std::mutex> lock(gate)
extern "C" const char *__stdcall GetErrorString(unsigned)
try
{
    return "Unable to initialize the Overseer music score.";
}
OV_FAILURE("Music error")
API OpenScoreOutput(unsigned short *handle)
try
{
    LOCK;
    if (!handle || worker || !open())
        return 1;
    quit = false;
    wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (wake)
        worker = (HANDLE)_beginthreadex(nullptr, 0, run, nullptr, 0, nullptr);
    if (!worker)
    {
        closePort();
        if (wake)
            CloseHandle(wake);
        wake = nullptr;
        return 1;
    }
    *handle = 1;
    return 0;
}
OV_FAILURE(1)
API MIDIUnInitDriver(unsigned)
try
{
    {
        LOCK;
        if (!worker)
            return 0;
        quit = true;
        SetEvent(wake);
    }
    WaitForSingleObject(worker, INFINITE);
    LOCK;
    CloseHandle(worker);
    worker = nullptr;
    closePort();
    stream.release();
    CloseHandle(wake);
    wake = nullptr;
    song = Song{};
    trigger = nullptr;
    log("output errors", failures);
    return 0;
}
OV_FAILURE(1)
API MIDISetMasterVolume(unsigned short v)
try
{
    LOCK;
    level = std::min(127u, unsigned(v));
    for (unsigned i = 0; i < 16; i++)
        volume(i);
    return 0;
}
OV_FAILURE(1)
API LoadScoreData(const Byte *data, unsigned n, unsigned short *handle, Trigger callback)
try
{
    LOCK;
    stop();
    trigger = nullptr;
    try
    {
        log("song bytes", n);
        if (!data || !n || !handle)
            throw "unknown";
        song.parse(data, n);
        if (preferRecording && !song.events.empty()) stream.prepare(song.events.back().tick);
        trigger = callback;
        *handle = 1;
        return 0;
    }
    catch (...)
    {
        song = Song{};
        return 1;
    }
}
OV_FAILURE(1)
API MIDIUnInitSong(unsigned)
try
{
    LOCK;
    stop();
    trigger = nullptr;
    song = Song{};
    return 0;
}
OV_FAILURE(1)
API MIDIStartSong(unsigned)
try
{
    LOCK;
    if (!worker || song.events.empty())
        return 1;
    if (preferRecording)
    {
        closePort();
        preferRecording = true;
        unsigned ticks = song.events.back().tick;
        if (stream.start(ticks, wake))
            log("recorded ticks", ticks);
        else
        {
            log("recording fallback", ticks);
            open(true);
        }
    }
    reset();
    cursor = 0;
    playing = true;
    paused = false;
    epoch = Clock::now();
    if (inactive)
        freeze = epoch;
    SetEvent(wake);
    log("start", song.notes);
    return 0;
}
OV_FAILURE(1)
API MIDIStopSong(unsigned)
try
{
    LOCK;
    stop();
    return 0;
}
OV_FAILURE(1)
API MIDIStopAllSongs()
try
{
    return MIDIStopSong(1);
}
OV_FAILURE(1)
API MIDISongDone(unsigned)
try
{
    LOCK;
    return !playing;
}
OV_FAILURE(1)
// A script pause and a background window may overlap. Keep the device
// and score loaded and move the epoch once for the entire suspended span.
void setPause(bool script, bool background)
{
    bool wasFrozen = paused || inactive;
    paused = script;
    inactive = background;
    if (!playing || wasFrozen == (paused || inactive))
        return;
    stream.pause(paused || inactive);
    if (wasFrozen)
    {
        epoch += Clock::now() - freeze;
        log("resume", unsigned(cursor));
    }
    else
    {
        freeze = Clock::now();
        silence();
        log("pause", unsigned(cursor));
    }
    SetEvent(wake);
}
extern "C" void __cdecl MIDIWindowActive(int active)
try
{
    LOCK;
    setPause(paused, !active);
}
OV_FAILURE_VOID
API MIDIPauseSong(unsigned, unsigned)
try
{
    LOCK;
    if (playing)
        setPause(true, inactive);
    return 0;
}
OV_FAILURE(1)
API MIDIResumeSong(unsigned)
try
{
    LOCK;
    setPause(false, inactive);
    return 0;
}
OV_FAILURE(1)
API MIDIBranchToSongID(unsigned, Byte id)
try
{
    LOCK;
    if (!playing || id >= 128 || song.markers[id] < 0)
        return 1;
    unsigned tick = song.markers[id];
    silence();
    // Advance past earlier events without replaying their callbacks.
    cursor = 0;
    while (cursor < song.events.size() && song.events[cursor].tick < tick)
        ++cursor;
    if (stream)
    {
        if (!stream.branch(tick)) fallbackAt(tick * recorded::perTick);
    }
    else restoreControllers();
    epoch = ((paused || inactive) ? freeze : Clock::now()) - offset(tick);
    SetEvent(wake);
    log("branch", id);
    return 0;
}
OV_FAILURE(1)
API MIDIReleaseDrivers()
try
{
    LOCK;
    closePort();
    return 0;
}
OV_FAILURE(1)
API MIDIAcquireDrivers()
try
{
    LOCK;
    return open() ? 0 : 1;
}
OV_FAILURE(1)
