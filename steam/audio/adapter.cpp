#include "contracts.h"
#include "sqsh.h"
#include "cues.h"
#include "../diagnostics.h"
#include <atomic>
#include <new>

namespace overseer
{

template <class Impl, class Interface> struct Object : Interface
{
    const GUID iid;
    std::atomic<ULONG> refs{1};
    explicit Object(GUID id) : iid(id)
    {
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **result) override
    {
        if (!result)
            return E_POINTER;
        *result = nullptr;
        if (id != IID_IUnknown && id != iid)
            return E_NOINTERFACE;
        *result = static_cast<Interface *>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override
    {
        return ++refs;
    }
    ULONG STDMETHODCALLTYPE Release() override
    {
        ULONG n = --refs;
        if (!n)
            delete static_cast<Impl *>(this);
        return n;
    }
};
struct Engine final : Object<Engine, Environment>
{
    Output out;
    Engine() : Object(engineApi)
    {
        trace("Overseer audio session");
    }
    HRESULT STDMETHODCALLTYPE configure(const DWORD *data) override
    {
        if (!data || data[0] != 20)
            return E_INVALIDARG;
        // The game's environment packet requests default spatial settings.
        trace("environment options %lu", data[1]);
        return S_OK;
    }
};
struct Client
{
    Engine *engine = nullptr;
    bool attach(IUnknown *parent)
    {
        if (!parent || engine)
            return false;
        Environment *e = nullptr;
        if (FAILED(parent->QueryInterface(engineApi, reinterpret_cast<void **>(&e))))
            return false;
        engine = static_cast<Engine *>(e);
        return true;
    }
    ~Client()
    {
        if (engine)
            engine->Release();
    }
};
using Guard = std::lock_guard<std::mutex>;
struct Ear final : Object<Ear, Receiver>, Client
{
    Ear() : Object(listenerApi)
    {
    }
    HRESULT STDMETHODCALLTYPE open(const DWORD *spec, IUnknown *parent) override
    {
        if (!spec || *spec != 16 || !attach(parent))
            return E_INVALIDARG;
        return engine->out.start() ? S_OK : E_FAIL;
    }
    HRESULT STDMETHODCALLTYPE orient(const Vec *forward, const Vec *up) override
    {
        if (!engine || !forward || !up)
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        auto &l = engine->out.mixer.listener;
        l.forward = *forward;
        l.up = *up;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE move(const Vec *p) override
    {
        if (!engine || !p)
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        engine->out.mixer.listener.position = *p;
        return S_OK;
    }
    HRESULT setConnected(bool value)
    {
        if (!engine)
            return E_UNEXPECTED;
        Guard g(engine->out.lock);
        engine->out.mixer.connected = value;
        if (!value)
            engine->out.mixer.clearRoom();
        trace("listener connected %d", value);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE connect() override
    {
        return setConnected(true);
    }
    HRESULT STDMETHODCALLTYPE disconnect() override
    {
        return setConnected(false);
    }
};

struct Channel final : Object<Channel, Emitter>, Client
{
    int id = -1;
    Voice *v = nullptr;
    unsigned submitted = 0;
    // The mixer borrows each packet until it signals the slot. R03.008
    // expands to 8228 bytes, beyond the old in-record buffers.
    int16_t packets[2][sqsh::pcmBytes / sizeof(int16_t)];
    Channel() : Object(emitterApi)
    {
    }
    ~Channel()
    {
        if (!v)
            return;
        Guard g(engine->out.lock);
        v->flush(nullptr);
        *v = Voice{};
        engine->out.allocated[id] = false;
    }
    HRESULT STDMETHODCALLTYPE open(const Stream *info, IUnknown *parent) override
    {
        if (!info || info->size != sizeof(Stream) || !info->format)
            return E_INVALIDARG;
        auto &f = *info->format;
        if (f.wf.wFormatTag != WAVE_FORMAT_PCM || f.wf.nChannels != 1 || f.wf.nSamplesPerSec != sourceRate ||
            f.wBitsPerSample != 16 || f.wf.nBlockAlign != 2)
            return E_INVALIDARG;
        if (!attach(parent))
            return E_INVALIDARG;
        auto &o = engine->out;
        Guard g(o.lock);
        for (int i = 0; i < voiceCount * profiles; ++i)
            if (!o.allocated[i])
            {
                o.allocated[i] = true;
                id = i;
                v = &o.mixer.voices[i];
                // The client selects flat, spatial or directional playback.
                v->source.spatial = info->flags != 15;
                v->source.directional = info->flags == 1;
                trace("emitter %d profile %lu", id, info->flags);
                return S_OK;
            }
        return E_OUTOFMEMORY;
    }
    HRESULT STDMETHODCALLTYPE getLevel(Level *x) override
    {
        if (!v || !x || x->size != sizeof(Level))
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        x->model = v->source.model;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE setLevel(const Level *x) override
    {
        if (!v || !x || x->size != sizeof(Level))
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        v->source.model = x->model;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE mute(BOOL b) override
    {
        if (!v)
            return E_UNEXPECTED;
        Guard g(engine->out.lock);
        v->muted = b != FALSE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE move(const Vec *p) override
    {
        if (!v || !p)
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        v->source.position = *p;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE face(const Vec *p) override
    {
        if (!v || !p)
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        v->source.direction = *p;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE status(Position *x) override
    {
        if (!v || !x || x->size != sizeof(Position))
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        *x = {sizeof(Position), v->pending() ? 1u : 0u, float(v->seconds()), 0, 0, v->muted ? 0 : v->source.model.gain};
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE flush() override
    {
        if (!v)
            return E_UNEXPECTED;
        Guard g(engine->out.lock);
        // A cancelled packet is not a request to refill its old slot.
        v->flush(nullptr);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE submit(const Clip *b) override
    {
        if (!v || !b || b->size != sizeof(Clip) || !b->pcm || (b->bytes & 1) || b->bytes > sqsh::pcmBytes)
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        if (!b->bytes)
        {
            if (b->signal)
                notify(b->signal);
            return S_OK;
        }
        // Discard an unconsumed notification from the previous playback.
        if (b->signal)
            ResetEvent(b->signal);
        if (!v->submit({b->pcm, b->bytes / 2, b->signal}))
        {
            trace("queue full %d", id);
            return E_FAIL;
        }
        if (++submitted <= 2)
        {
            auto &s = v->source;
            auto &m = s.model;
            auto &l = engine->out.mixer.listener;
            trace("emitter %d bytes=%lu level=%.3f inner(B,F)=%g,%g outer(B,F)=%g,%g pos=%g,%g,%g dir=%g,%g,%g "
                  "listener=%g,%g,%g forward=%g,%g,%g",
                  id, b->bytes, m.gain, m.nearBack, m.nearFront, m.farBack, m.farFront, s.position.x, s.position.y,
                  s.position.z, s.direction.x, s.direction.y, s.direction.z, l.position.x, l.position.y, l.position.z,
                  l.forward.x, l.forward.y, l.forward.z);
        }
        return S_OK;
    }
};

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
// Queue entry points are also called directly by the game at cue start.
// The refill worker can enter recursively using the same playback lock.
static int readAudio(Record handle, Record out, unsigned amount)
{
    using Read = int(__thiscall *)(Record, Record, Record, int);
    auto manager = *client<Record *>(0x53e838);
    return client<Read>(0x49f269)(manager, handle, out, int(amount));
}
static void queuePacket(Record cue, int slot, bool streaming)
{
    if (unsigned(slot) >= 2) return;
    PlaybackLock guard(true);
    auto &cursor = field<unsigned>(cue, 0x38);
    unsigned length = field<unsigned>(cue, 0x34);
    auto *channel = static_cast<Channel *>(field<Emitter *>(cue, 0x40c8));
    if (!channel) return;
    auto &clip = field<Clip>(cue, 0x54 + slot * 0x2028);
    const unsigned char *input = nullptr;
    unsigned available = cursor < length ? length - cursor : 0;
    if (streaming)
    {
        auto *window = cue + 0x40e0;
        auto &fetched = field<unsigned>(cue, 0x60e4);
        auto read = [&](Record out, unsigned amount) {
            return readAudio(field<Record>(cue, 0x40dc), out, amount) == int(amount);
        };
        if (sqsh::refill(window, field<unsigned>(cue, 0x60e0), fetched, length, read) && fetched >= cursor)
        {
            input = window;
            available = fetched - cursor;
            if (available > sqsh::compressedBytes) available = sqsh::compressedBytes;
        }
    }
    else
    {
        field<unsigned>(cue, 0x3c) = cursor;
        if (auto base = field<Record>(cue, 0x2c)) input = base + cursor;
    }

    unsigned consumed;
    auto *samples = channel->packets[slot];
    clip.bytes = sqsh::packet(input, available, reinterpret_cast<Record>(samples), consumed);
    if (consumed)
    {
        cursor += consumed;
        if (streaming) field<unsigned>(cue, 0x60e0) = consumed;
    }
    else
    {
        // Complete the empty slot so a short read cannot strand the worker.
        trace("Invalid SQSH packet at %u of %u", cursor, length);
        // A malformed loop must also stop requesting fresh packets.
        field<unsigned>(cue, 0x34) = cursor = 0;
    }
    Clip submitted = clip;
    submitted.pcm = samples;
    channel->submit(&submitted);
}
extern "C" void __fastcall QueueScene(Record cue, void *, int slot)
try
{
    queuePacket(cue, slot, false);
}
OV_FAILURE_VOID
extern "C" void __fastcall QueueSpeech(Record cue, void *, int slot)
try
{
    queuePacket(cue, slot, true);
}
OV_FAILURE_VOID
using Control = void(__thiscall *)(Record, int);
struct CueOps
{
    Record mixer;
    void stop(unsigned index) const { client<Control>(0x4f258e)(mixer, index); }
    void stream(cues::Slot *slot) const
    {
        using Start = void(__thiscall *)(Record, cues::Slot *);
        client<Start>(0x4f2450)(mixer, slot);
    }
    void scene(cues::Slot *slot) const
    {
        using Start = void(__thiscall *)(Record, cues::Slot *, int);
        client<Start>(0x4f23bd)(mixer, slot, 0);
    }
};
static void applyGain(void *profile, float gain)
{
    auto voice = static_cast<Emitter *>(profile);
    Level level{sizeof(Level)};
    if (voice && SUCCEEDED(voice->getLevel(&level)))
    {
        level.model.gain = gain;
        voice->setLevel(&level);
    }
}
struct RoomSound
{
    unsigned flags;
    Record data;
    Vec position, direction;
    float gain, nearBack, farBack, nearFront, farFront;
};
static_assert(sizeof(RoomSound) == 0x34);

static bool prepare(cues::Slot &slot, Record data, unsigned available, int loops, int next, bool spatial)
{
    using Parse = unsigned(__cdecl *)(Record, Record);
    if (!data || available < sizeof(slot.wave)) return false;
    unsigned offset = client<Parse>(0x4f3588)(data, slot.wave);
    return offset <= available && slot.prepare(offset, field<unsigned>(slot.wave, 4), loops, next, spatial);
}
extern "C" int __fastcall PrepareRoom(Record mixer, void *, RoomSound *sound, int loops, int next)
try
{
    PlaybackLock guard(mixer);
    auto &bank = *reinterpret_cast<cues::Bank *>(mixer);
    if (!bank.enabled || !sound) return -1;
    using Find = int(__thiscall *)(Record);
    int index = client<Find>(0x4f1eeb)(mixer);
    if (unsigned(index) >= cues::speech) return -1;
    auto &slot = *bank.slots[index];
    bool spatial = (sound->flags & 2) != 0;
    // The room bank supplies a pointer with no independent byte count.
    if (!prepare(slot, sound->data, 256, loops, next, spatial)) return -1;
    slot.source = slot.location = sound;
    slot.payload = sound->data + (field<unsigned>(slot.wave, 4) - slot.length + 8);
    auto voice = static_cast<Emitter *>(slot.active);
    voice->mute(FALSE);
    if (spatial)
    {
        Level level{sizeof(Level), {sound->nearBack, sound->nearFront, sound->farBack,
                                    sound->farFront, sound->gain * bank.master}};
        voice->setLevel(&level);
        Vec position = sound->position;
        position.z = -position.z;
        voice->move(&position);
        voice->face(&sound->direction);
    }
    else applyGain(voice, bank.master);
    return index;
}
OV_FAILURE(-1)

extern "C" int __fastcall PrepareSpeech(Record mixer, void *, Record file)
try
{
    PlaybackLock guard(mixer);
    auto &bank = *reinterpret_cast<cues::Bank *>(mixer);
    auto *slot = bank.lookup(cues::speech);
    if (!slot) return cues::speech;
    if (slot->state != cues::closed) bank.reset(cues::speech, CueOps{mixer});
    auto record = reinterpret_cast<Record>(slot);
    constexpr unsigned prefix = 256;
    Record header = record + 0x5fe0;
    std::memset(header, 0, prefix);
    int bytes = readAudio(file, header, prefix);
    if (bytes <= 0 || bytes > int(prefix) || !prepare(*slot, header, bytes, 1, -1, false))
    {
        if (file) client<Control>(0x49ef6d)(*client<Record *>(0x53e838), int(file));
        return -1;
    }
    field<Record>(record, 0x40dc) = file;
    unsigned offset = field<unsigned>(slot->wave, 4) - slot->length + 8;
    unsigned keep = bytes - offset;
    if (keep > slot->length) keep = slot->length;
    // Right-align the retained bytes just like a normal window refill.
    std::memmove(header + prefix - keep, header + offset, keep);
    field<unsigned>(record, 0x60e0) = sqsh::compressedBytes - keep;
    field<unsigned>(record, 0x60e4) = keep;
    static_cast<Emitter *>(slot->active)->mute(FALSE);
    applyGain(slot->active, bank.master);
    return cues::speech;
}
OV_FAILURE(-1)

bool puzzleCueActive(Record mixer, int index)
try
{
    PlaybackLock guard(mixer);
    auto slot = reinterpret_cast<cues::Bank *>(mixer)->lookup(index);
    return slot && (slot->state == cues::playing || slot->state == cues::paused);
}
OV_FAILURE(false)

extern "C" void __fastcall StartCue(Record mixer, void *, int index)
try
{
    PlaybackLock guard(mixer);
    reinterpret_cast<cues::Bank *>(mixer)->start(index, CueOps{mixer});
}
OV_FAILURE_VOID
extern "C" void __fastcall StopCue(Record mixer, void *, int index)
try
{
    PlaybackLock guard(mixer);
    CueOps{mixer}.stop(index);
}
OV_FAILURE_VOID
extern "C" void __fastcall ResetCue(Record mixer, void *, int index)
try
{
    PlaybackLock guard(mixer);
    reinterpret_cast<cues::Bank *>(mixer)->reset(index, CueOps{mixer});
}
OV_FAILURE_VOID
extern "C" void __fastcall MasterGain(Record mixer, void *, float gain)
try
{
    PlaybackLock guard(mixer);
    reinterpret_cast<cues::Bank *>(mixer)->setMaster(gain, applyGain);
}
OV_FAILURE_VOID
extern "C" void __fastcall CueGain(Record mixer, void *, int index, float gain)
try
{
    PlaybackLock guard(mixer);
    reinterpret_cast<cues::Bank *>(mixer)->setGain(index, gain, applyGain);
}
OV_FAILURE_VOID
extern "C" void __fastcall PauseAllCues(Record mixer, void *)
try
{
    PlaybackLock guard(mixer);
    cues::all(cues::pause, [&](unsigned i) { client<Control>(0x4f26ed)(mixer, i); });
}
OV_FAILURE_VOID
extern "C" void __fastcall ResumeAllCues(Record mixer, void *)
try
{
    PlaybackLock guard(mixer);
    cues::all(cues::resume, [&](unsigned i) { client<Control>(0x4f27da)(mixer, i); });
}
OV_FAILURE_VOID
extern "C" void __fastcall StopAllCues(Record mixer, void *)
try
{
    PlaybackLock guard(mixer);
    cues::all(cues::stop, [&](unsigned i) { client<Control>(0x4f258e)(mixer, i); });
}
OV_FAILURE_VOID

extern "C" DWORD WINAPI AudioRefill(void *context)
try
{
    auto mixer = static_cast<Record>(context);
    auto events = reinterpret_cast<HANDLE *>(mixer + 0x4c);
    for (;;)
    {
        DWORD event = WaitForMultipleObjects(34, events, FALSE, INFINITE);
        if (event >= 33)
            return 0;
        if (event >= 22)
            continue;
        PlaybackLock guard(mixer);
        int index = event / 2, slot = event & 1;
        Record cue = field<Record>(mixer, 0xc + index * 4);
        if (!cue || field<int>(cue, 0x40a4) != 1)
            continue;
        auto channel = static_cast<Channel *>(field<Emitter *>(cue, 0x40c8));
        bool pending;
        {
            Guard output(channel->engine->out.lock);
            // A stop and restart may have overtaken this wake-up.
            if (channel->v->owns(events[event]))
                continue;
            pending = channel->v->pending() != 0;
        }
        auto &offset = field<unsigned>(cue, 0x38);
        auto &remaining = field<int>(cue, 0x44);
        auto action = nextPacket(offset, field<unsigned>(cue, 0x34), index == 10,
                                 field<int>(cue, 0x40), remaining, pending);
        if (action == PacketAction::drain)
            continue;
        if (action == PacketAction::repeat)
        {
            offset = 0;
            trace("loop %d slot %d queued %d", index, slot, int(pending));
        }
        if (action != PacketAction::finish)
        {
            queuePacket(cue, slot, index == 10);
            continue;
        }
        client<Control>(0x4f258e)(mixer, index);
        if (index != 10)
        {
            int next = field<int>(cue, 0x48);
            if (next != -1)
                reinterpret_cast<cues::Bank *>(mixer)->start(next, CueOps{mixer});
            if (field<unsigned>(cue, 0x30) & 1)
                field<int>(cue, 0x40a4) = 3;
        }
    }
}
OV_FAILURE(0)
#include "session.inl"
} // namespace overseer
