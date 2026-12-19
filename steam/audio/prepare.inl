using Control = gameAbi::Method<void, int>;
struct CueOps
{
    Record mixer;
    void stop(unsigned index) const { game<Control>(audioEntry::stop)(mixer, index); }
    void stream(cues::Slot *slot) const
    {
        using Start = gameAbi::Method<void, cues::Slot *>;
        game<Start>(audioEntry::startSpeech)(mixer, slot);
    }
    void scene(cues::Slot *slot) const
    {
        using Start = gameAbi::Method<void, cues::Slot *, int>;
        game<Start>(audioEntry::startRoom)(mixer, slot, 0);
    }
};
// The caller holds the output lock across both profiles of every affected cue.
static void applyGain(void *profile, float gain)
{
    if (auto channel = channelFor(profile))
        channel->v->source.model.gain = gain;
}

// Commit a camera pose in one transaction. The audio thread must never
// see a new position paired with the previous frame's orientation.
extern "C" void __fastcall PlaceListener(Session *session, void *, const Vec *position,
                                         const Vec *forward, const Vec *up)
try
{
    if (!session || !session->enabled || !position || !forward || !up) return;
    auto &output = session->engine->out;
    Guard lock(output.lock);
    output.mixer.listener = {*position, *forward, *up};
}
OV_FAILURE_VOID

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
    unsigned offset = game<Parse>(audioEntry::readWave)(data, slot.wave);
    return offset <= available && slot.prepare(offset, at<unsigned>(slot.wave, 4), loops, next, spatial);
}
extern "C" int __fastcall PrepareRoom(Record mixer, void *, RoomSound *sound, int loops, int next)
try
{
    PlaybackLock guard(mixer);
    auto &bank = *reinterpret_cast<cues::Bank *>(mixer);
    if (!bank.enabled || !sound) return -1;
    using Find = gameAbi::Method<int>;
    int index = game<Find>(audioEntry::findRoomSlot)(mixer);
    if (unsigned(index) >= cues::speech) return -1;
    auto &slot = *bank.slots[index];
    bool spatial = (sound->flags & 2) != 0;
    // The room bank supplies a pointer with no independent byte count.
    if (!prepare(slot, sound->data, 256, loops, next, spatial)) return -1;
    slot.source = slot.location = sound;
    slot.payload = sound->data + (at<unsigned>(slot.wave, 4) - slot.length + 8);
    auto channel = channelFor(slot.active);
    Guard lock(channel->engine->out.lock);
    auto &voice = *channel->v;
    voice.muted = false;
    if (spatial)
    {
        auto &source = voice.source;
        source.model = {sound->nearBack, sound->nearFront, sound->farBack,
                        sound->farFront, sound->gain * bank.master};
        source.position = sound->position;
        source.position.z = -source.position.z;
        source.direction = sound->direction;
    }
    else voice.source.model.gain = bank.master;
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
    auto &stream = *reinterpret_cast<SpeechCue*>(slot);
    constexpr unsigned prefix = 256;
    Record header = stream.window + (sizeof(stream.window) - prefix);
    std::memset(header, 0, prefix);
    int bytes = readAudio(file, header, prefix);
    if (bytes <= 0 || bytes > int(prefix) || !prepare(*slot, header, bytes, 1, -1, false))
    {
        if (file) game<Control>(gameEntry::closeStream)(*game<Record *>(gameSlot::packReader), int(file));
        return -1;
    }
    stream.file = file;
    unsigned offset = at<unsigned>(slot->wave, 4) - slot->length + 8;
    unsigned keep = bytes - offset;
    if (keep > slot->length) keep = slot->length;
    // Right-align the retained bytes just like a normal window refill.
    std::memmove(header + prefix - keep, header + offset, keep);
    stream.consumed = sqsh::compressedBytes - keep;
    stream.fetched = keep;
    auto channel = channelFor(slot->active);
    Guard lock(channel->engine->out.lock);
    channel->v->muted = false;
    channel->v->source.model.gain = bank.master;
    return cues::speech;
}
OV_FAILURE(-1)
