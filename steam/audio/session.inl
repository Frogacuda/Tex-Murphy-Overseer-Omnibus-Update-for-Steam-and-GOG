// Records exposed to scripts keep their original x86 offsets. The
// session owns every slot, both profiles and the refill worker.
struct Session
{
    Engine *engine;
    Environment *environment;
    Ear *listener;
    Record slots[11];
    DWORD reserved[5];
    HANDLE events[34];
    HANDLE worker;
    DWORD workerId;
    float master;
    int com, created, attached, connected, channels, enabled, signals, started, locked;
};
static_assert(sizeof(Session) == 0x104);
static_assert(offsetof(Session, events) == 0x4c && offsetof(Session, enabled) == 0xf4);

extern "C" Record __fastcall OpenProfiles(Record record, void *, Environment *environment, int mode)
try
{
    auto &slot = *reinterpret_cast<cues::Slot *>(record);
    slot.flags = 1;
    slot.state = cues::closed;
    slot.gain = 1;
    slot.loops = 0;
    auto &opened = field<int>(record, 0x40d8);
    opened = 0;
    const PCMWAVEFORMAT pcm{{WAVE_FORMAT_PCM, 1, sourceRate, sourceRate * 2, 2}, 16};
    for (unsigned i = 0; i < 2; ++i)
    {
        auto voice = new (std::nothrow) Channel;
        if (!voice) return record;
        slot.profiles[i] = static_cast<Emitter *>(voice);
        DWORD flags = i == 0 ? 15 : mode == 3 ? 1 : 5;
        const Stream stream{sizeof(Stream), flags, 0, &pcm, 0};
        if (FAILED(voice->open(&stream, environment))) return record;
        voice->mute(TRUE);
        auto &clip = field<Clip>(record, 0x54 + i * 0x2028);
        clip.size = sizeof(Clip);
        clip.bytes = 8192;
        clip.pcm = reinterpret_cast<const int16_t *>(&clip + 1);
    }
    opened = 1;
    return record;
}
OV_FAILURE(record)

static bool openSession(Session &s, int mode)
{
    s.master = 1;
    // The original game also uses COM on its main thread. Balance only
    // our own successful initialization, including S_FALSE.
    HRESULT result = CoInitialize(nullptr);
    s.com = SUCCEEDED(result);
    if (!s.com && result != RPC_E_CHANGED_MODE) return false;
    s.engine = new (std::nothrow) Engine;
    if (!s.engine) return false;
    s.created = 1;
    s.environment = s.engine;
    s.environment->AddRef();
    s.attached = 1;
    s.listener = new (std::nothrow) Ear;
    DWORD spec[] = {16, 0, 0, 0};
    if (!s.listener || FAILED(s.listener->open(spec, s.environment))) return false;
    s.connected = 1;
    for (unsigned i = 0; i <= cues::speech; ++i)
    {
        bool streamed = i == cues::speech;
        Record slot = new (std::nothrow) unsigned char[streamed ? 0x60e8 : 0x40dc]();
        if (!slot) return false;
        s.slots[i] = slot;
        if (streamed)
        {
            using Initialize = Record(__thiscall *)(Record, Environment *, int);
            client<Initialize>(0x4f32ed)(slot, s.environment, mode);
        }
        else OpenProfiles(slot, nullptr, s.environment, mode);
        if (!field<int>(slot, 0x40d8)) return false;
    }
    s.channels = 1;
    for (auto &event : s.events)
    {
        event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event) return false;
    }
    s.signals = 1;
    for (unsigned i = 0; i <= cues::speech; ++i)
    {
        field<Clip>(s.slots[i], 0x54).signal = s.events[2*i];
        field<Clip>(s.slots[i], 0x207c).signal = s.events[2*i+1];
    }
    if (!InitializeCriticalSectionAndSpinCount(client<CRITICAL_SECTION *>(0x5952e0), 0)) return false;
    s.locked = 1;
    s.worker = CreateThread(nullptr, 0, AudioRefill, &s, 0, &s.workerId);
    if (!s.worker) return false;
    s.started = s.enabled = 1;
    return true;
}

static void closeSession(Session &s)
{
    if (s.worker)
    {
        SetEvent(s.events[33]);
        WaitForSingleObject(s.worker, INFINITE);
        CloseHandle(s.worker);
    }
    // Flush while completion handles are still valid. Nothing can
    // requeue a packet once the worker has joined.
    for (int i = cues::speech; i >= 0; --i)
    {
        Record slot = s.slots[i];
        if (!slot) continue;
        if (s.enabled) CueOps{reinterpret_cast<Record>(&s)}.stop(i);
        using Release = void(__thiscall *)(Record);
        client<Release>(i == cues::speech ? 0x4f3377 : 0x4f316b)(slot);
        delete[] slot;
    }
    for (auto event : s.events) if (event) CloseHandle(event);
    if (s.listener) s.listener->Release();
    if (s.environment) s.environment->Release();
    if (s.engine) s.engine->Release();
    if (s.locked) DeleteCriticalSection(client<CRITICAL_SECTION *>(0x5952e0));
    if (s.com) CoUninitialize();
    s = {};
}

extern "C" Session *__fastcall OpenSession(Session *session, void *, int mode)
try
{
    *session = {};
    try
    {
        if (openSession(*session, mode)) return session;
    }
    catch (...) { diagnostics::log("Audio initialization failed"); }
    closeSession(*session);
    return session;
}
OV_FAILURE(session)

extern "C" void __fastcall CloseSession(Session *session, void *)
try
{
    closeSession(*session);
}
OV_FAILURE_VOID
