// Queue entry points are also called directly by the game at cue start.
// The refill worker can enter recursively using the same playback lock.
static int readAudio(Record handle, Record out, unsigned amount)
{
    using Read = gameAbi::Method<int, Record, Record, int>;
    auto manager = *game<Record *>(gameSlot::packReader);
    return game<Read>(gameEntry::readStream)(manager, handle, out, int(amount));
}
static void queuePacket(Record cue, int slot, bool streaming)
{
    if (unsigned(slot) >= packetsPerCue) return;
    PlaybackLock guard(true);
    auto &voice = *reinterpret_cast<cues::Slot*>(cue);
    auto &cursor = voice.cursor;
    unsigned length = voice.length;
    auto *channel = static_cast<Channel *>(static_cast<Emitter *>(voice.active));
    if (!channel) return;
    auto &clip = packetClip(voice, slot);
    const unsigned char *input = nullptr;
    unsigned available = cursor < length ? length - cursor : 0;
    if (streaming)
    {
        auto &stream = *reinterpret_cast<SpeechCue*>(cue);
        auto *window = stream.window;
        auto &fetched = stream.fetched;
        auto read = [&](Record out, unsigned amount) {
            return readAudio(stream.file, out, amount) == int(amount);
        };
        if (sqsh::refill(window, stream.consumed, fetched, length, read) && fetched >= cursor)
        {
            input = window;
            available = fetched - cursor;
            if (available > sqsh::compressedBytes) available = sqsh::compressedBytes;
        }
    }
    else
    {
        voice.previous = cursor;
        if (auto base = voice.payload) input = base + cursor;
    }

    unsigned consumed;
    auto *samples = channel->packets[slot];
    clip.bytes = sqsh::packet(input, available, reinterpret_cast<Record>(samples), consumed);
    if (consumed)
    {
        cursor += consumed;
        if (streaming) reinterpret_cast<SpeechCue*>(cue)->consumed = consumed;
    }
    else
    {
        // Complete the empty slot so a short read cannot strand the worker.
        trace("Invalid SQSH packet at %u of %u", cursor, length);
        // A malformed loop must also stop requesting fresh packets.
        voice.length = cursor = 0;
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
