#pragma once

namespace cues
{
// Ten room channels followed by a single streamed narration channel.
// These records belong to the game. PCM buffers live in the mixer.
constexpr unsigned speech = 10;
enum State : int { ready, playing, paused, closed };
struct Slot
{
    unsigned char wave[44];
    const unsigned char *payload;
    unsigned flags, length, cursor, previous;
    int loops, remaining;
    int next;
    float startTime;
    float gain;
    unsigned char queue[0x40a4 - 0x54];
    State state;
    void *source, *location;
    unsigned char reserved[0x40c8 - 0x40b0];
    void *active;
    void *profiles[2];

    // The RIFF size excludes the tag and size word. The payload starts
    // after the actual data header, which can follow extra chunks.
    bool prepare(unsigned offset, unsigned riffSize, int count, int successor, bool spatial)
    {
        if (offset < sizeof(wave) || offset > 256 || riffSize <= offset-8) return false;
        active = profiles[spatial];
        if (!active) return false;
        length = riffSize - (offset-8);
        flags = 1;
        state = ready;
        loops = remaining = count;
        next = successor;
        cursor = previous = 0;
        gain = 1;
        return true;
    }
};
struct Bank
{
    unsigned prefix[3];
    Slot *slots[speech + 1];
    unsigned char reserved[0xdc - 0x38];
    float master;
    unsigned char config[0xf4 - 0xe0];
    int enabled;

    Slot *lookup(unsigned index) const
    {
        return enabled && index <= speech ? slots[index] : nullptr;
    }

    template<class Controls> void start(unsigned index, Controls ops)
    {
        Slot *slot = lookup(index);
        if (!slot || slot->state == closed) return;
        if (slot->state == playing || slot->state == paused) ops.stop(index);
        if (index == speech) ops.stream(slot);
        else
        {
            slot->remaining = slot->loops;
            ops.scene(slot);
        }
    }

    template<class Controls> void reset(unsigned index, Controls ops)
    {
        if (Slot *slot = lookup(index))
        {
            ops.stop(index);
            slot->state = closed;
        }
    }

    static float clamp(float gain)
    {
        if (!(gain >= 0)) return 0;
        return gain > 1 ? 1 : gain;
    }

    template<class Apply> void setMaster(float gain, Apply apply)
    {
        if (!enabled) return;
        gain = clamp(gain);
        for (Slot *slot : slots)
            if (slot) for (void *voice : slot->profiles) apply(voice, slot->gain * gain);
        master = gain;
    }

    template<class Apply> void setGain(unsigned index, float gain, Apply apply)
    {
        if (Slot *slot = lookup(index))
        {
            slot->gain = clamp(gain);
            for (void *voice : slot->profiles) apply(voice, slot->gain * master);
        }
    }
};
static_assert(sizeof(Bank) == 0xf8 && sizeof(Slot) == 0x40d4);

enum Action { pause, resume, stop };
template<class Control> void all(Action action, Control control)
{
    // Pausing closes the stream. Only room sounds can be resumed.
    unsigned count = action == resume ? speech : speech + 1;
    for (unsigned i = 0; i < count; ++i) control(i);
}
}
