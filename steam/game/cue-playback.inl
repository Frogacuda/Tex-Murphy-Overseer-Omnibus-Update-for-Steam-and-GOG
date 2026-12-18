// The host serializes the public cue operations. Channel ten streams
// from an archive and closes its handle when stopped.
struct CueChannels {
    struct Stream : SceneSlot { unsigned reserved; int handle; };
    unsigned prefix[3];
    SceneSlot* channels[10];
    Stream* stream;
    unsigned char gap[0xf4 - 0x38];
    int enabled;
    void StartAt(SceneSlot*, int);
    void StartSpecial(SceneSlot*);
    void Prepare(int);
    void Pause(int);
    void Resume(int);
    void beginCue(SceneSlot*, int);
};
static_assert(sizeof(SceneSlot) == 0x40d8);
static_assert(sizeof(SceneSlot::Position) == 24);

void CueChannels::StartAt(SceneSlot* slot, int offset)
{
    SceneSlot::Position info{};
    info.size = sizeof(info);
    slot->owner->methods->position(slot->owner, &info);
    if (!offset) slot->startTime = info.time;
    slot->state = SceneSlot::Playing;
    slot->cursor = slot->previous = offset;
    slot->queueNormal(0);
    if (slot->cursor < slot->length) slot->queueNormal(1);
}

void CueChannels::StartSpecial(SceneSlot* slot)
{
    slot->state = SceneSlot::Playing;
    slot->cursor = slot->previous = 0;
    slot->queueStream(0);
    if (slot->cursor < slot->length) slot->queueStream(1);
}

void CueChannels::Prepare(int index)
{
    if (unsigned(index) > 10 || !enabled) return;
    SceneSlot* slot = index == 10 ? stream : channels[index];
    if (slot->state == SceneSlot::Ready || slot->state == SceneSlot::Closed) return;
    slot->state = SceneSlot::Ready;
    slot->owner->methods->stop(slot->owner);
    if (index == 10) {
        slot->state = SceneSlot::Closed;
        packReader->closeStream(stream->handle);
    }
}

void CueChannels::Pause(int index)
{
    if (unsigned(index) > 10 || !enabled) return;
    if (index == 10) {
        reinterpret_cast<ChannelBank*>(this)->resetChannel(index);
        return;
    }
    SceneSlot* slot = channels[index];
    if (slot->state != SceneSlot::Playing) return;
    SceneSlot::Position info{};
    info.size = sizeof(info);
    slot->owner->methods->position(slot->owner, &info);
    slot->state = SceneSlot::Paused;
    slot->owner->methods->stop(slot->owner);
    slot->startTime -= info.time;
    slot->cursor = slot->previous;
}

void CueChannels::Resume(int index)
{
    if (unsigned(index) >= 10 || !enabled) return;
    SceneSlot* slot = channels[index];
    if (slot->state == SceneSlot::Paused) beginCue(slot, slot->cursor);
}
