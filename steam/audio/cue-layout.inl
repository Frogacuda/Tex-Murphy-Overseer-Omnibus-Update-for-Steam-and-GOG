// Records exposed to scripts keep their original x86 offsets. The
// session owns every slot, both profiles and the refill worker.
constexpr unsigned cueCount = cues::speech + 1;
constexpr unsigned packetsPerCue = 2;
constexpr unsigned packetEvents = cueCount * packetsPerCue;
// The game reserves a third event per cue, then one shutdown event.
constexpr unsigned shutdownEvent = packetEvents + cueCount;
struct Session
{
    Engine *engine;
    Environment *environment;
    Ear *listener;
    Record slots[cueCount];
    DWORD reserved[5];
    HANDLE events[shutdownEvent + 1];
    HANDLE worker;
    DWORD workerId;
    float master;
    int com, created, attached, connected, channels, enabled, signals, started, locked;
};
static_assert(sizeof(Session) == 0x104);
static_assert(offsetof(Session, events) == 0x4c && offsetof(Session, enabled) == 0xf4);

static_assert(offsetof(Session, slots) == offsetof(cues::Bank, slots));
static_assert(offsetof(Session, master) == offsetof(cues::Bank, master));
static_assert(offsetof(Session, locked) == 0x100);

struct RoomCue {
    cues::Slot slot;
    unsigned reserved;
    int opened;
};
struct SpeechCue {
    RoomCue room;
    Record file;
    unsigned char window[sqsh::compressedBytes];
    unsigned consumed, fetched;
};
static_assert(sizeof(RoomCue) == 0x40dc && offsetof(RoomCue, opened) == 0x40d8);
static_assert(sizeof(SpeechCue) == 0x60e8 && offsetof(SpeechCue, window) == 0x40e0);
static_assert(offsetof(SpeechCue, consumed) == 0x60e0 && offsetof(SpeechCue, fetched) == 0x60e4);

// The original clip headers and signal handles remain in the game record.
// The output channel supplies the actual PCM samples when it submits.
constexpr unsigned clipBytes = 8192;
constexpr unsigned clipStride = sizeof(Clip) + clipBytes;
static_assert(offsetof(cues::Slot, queue) == 0x54);
static_assert(sizeof(cues::Slot::queue) == packetsPerCue * clipStride);
static Clip& packetClip(cues::Slot& slot, unsigned index) {
    return at<Clip>(slot.queue, index * clipStride);
}
