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
