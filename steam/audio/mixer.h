#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace overseer
{
constexpr int sourceRate = 22050, outputRate = 48000;
constexpr int voiceCount = 11, profiles = 2;
struct Vec
{
    float x = 0, y = 0, z = 0;
};
struct Listener
{
    Vec position{}, forward{0, 0, 1}, up{0, 1, 0};
};
struct Model
{
    float nearBack = 1, nearFront = 1, farBack = 100, farFront = 100, gain = 1;
};
struct Source
{
    Vec position{}, direction{0, 0, 1};
    Model model{};
    bool spatial = false, directional = false;
};
// Direct-path amplitude relative to the source level. cosine = +1 in front.
float distanceGain(const Model &, float distance, float cosine);
// One completion per decoded slot. The output lock serializes publication,
// cancellation and consumption. A delayed worker must see playback order
// even when both packets finish before its next wake.
constexpr unsigned packetsPerCue = 2;
struct Completions
{
    static constexpr unsigned capacity = voiceCount * packetsPerCue;
    bool empty() const { return !count; }
    void cancel(unsigned id)
    {
        if (id >= capacity || !ready[id]) return;
        unsigned i = 0;
        while (order[i] != id) ++i;
        for (++i; i < count; ++i) order[i-1] = order[i];
        --count;
        ready[id] = false;
    }
    void publish(unsigned id)
    {
        if (id >= capacity || ready[id]) return;
        ready[id] = true;
        order[count++] = id;
    }
    unsigned take()
    {
        if (!count) return capacity;
        unsigned id = order[0];
        cancel(id);
        return id;
    }
private:
    unsigned order[capacity]{}, count = 0;
    bool ready[capacity]{};
};

struct Block
{
    const int16_t *samples = nullptr;
    size_t frames = 0;
    void *token = nullptr;
    unsigned refill = Completions::capacity;
};
using Complete = void (*)(void *);
struct Voice
{
    Source source;
    bool muted = false;
    double seconds() const
    {
        return double(played) / clockRate;
    }
    size_t pending() const
    {
        return count;
    }
    bool submit(Block);
    void flush(Complete);

  private:
    friend struct Mixer;
    std::array<Block, packetsPerCue> queue{};
    size_t count = 0;
    unsigned cursor = 0;
    unsigned clockRate = outputRate;
    std::array<float, 16> previous{};
    float sample() const;
    uint64_t played = 0;
    std::array<float, 32> history{};
    unsigned head = 0;
    float left = 0, right = 0, lag = 0, filtered = 0;
    std::array<float, 5> speakers{};
    bool cold = true;
    void pop(Complete);
};
struct Mixer
{
    Listener listener;
    Completions completed;
    std::array<Voice, voiceCount * profiles> voices{};
    bool connected = true;
    explicit Mixer(unsigned hz = outputRate);
    void setRoom(float seconds, float intensity);
    // One serialized owner. Completion callbacks only signal consumers.
    // Interleaved L/R or L/R/C/LFE/SL/SR (rear pair on back-speaker devices).
    void render(float *output, size_t frames, Complete, bool surround = false);
    void clearRoom();

  private:
    friend struct Output;
    void configureRate(unsigned requested);
    unsigned hz;
    unsigned lengths[4]{};
    float roomMix = 0, bass1 = 0, bass2 = 0;
    bool multichannel = false;
    struct Path
    {
        std::array<float, 2017> data{};
        unsigned position = 0;
        float filtered = 0, feedback = 0;
    };
    std::array<Path, 4> paths{};
};
} // namespace overseer
