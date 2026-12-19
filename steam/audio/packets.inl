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
