#pragma once
#include <memory>
#include <future>
#include <atomic>
#include "../audio/device.h"
// dr_libs dfbebc36e7a17a0f9511798c1bd77d96f0e74413, MIT-0.
#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_OGG
#pragma warning(push, 0)
#include "dr_flac.h"
#pragma warning(pop)

namespace recorded
{
constexpr unsigned rate = 48000, frames = rate / 50, perTick = rate / score::ticksPerSecond;
static_assert(rate % score::ticksPerSecond == 0);
template<class Sink> class Recording
{
    // One resident score. Decode on a temporary loader so opening a room
    // never makes the game or the shared mixer decode minutes of FLAC.
    using Samples = std::unique_ptr<short[]>;
    std::future<Samples> loading;
    std::shared_ptr<std::atomic<bool>> cancel;
    Samples pcm;
    unsigned cachedTicks = 0, length = 0;
    static Samples decode(std::wstring path, unsigned length, std::shared_ptr<std::atomic<bool>> stop)
    {
        std::unique_ptr<drflac, decltype(&drflac_close)> file(drflac_open_file_w(path.c_str(), nullptr), drflac_close);
        if (!file || file->channels != 2 || file->sampleRate != rate || file->bitsPerSample != 16 ||
            file->totalPCMFrameCount != length) return {};
        Samples data(new short[length * 2]);
        for (unsigned i = 0; i < length; )
        {
            if (stop->load()) return {};
            const auto n = std::min(8192u,length-i);
            if (drflac_read_pcm_frames_s16(file.get(), n, data.get()+2*i) != n) return {};
            i += n;
        }
        return data;
    }
    Sink voice;
    bool active = false;
    struct Block { playback::Frame ticket = 0; unsigned tag = 0; short data[frames * 2]{}; };
    static constexpr unsigned capacity = 4; // Four 20 ms blocks, refilled individually.
    Block blocks[capacity];
    unsigned head = 0, count = 0, next = 0, played = 0;
    int gain = 0;
public:
    ~Recording() { release(); }
    explicit operator bool() const { return active; }
    void close()
    {
        voice.close();
        active = false;
        head = count = next = played = 0;
        gain = 0;
        fade = overlap;
    }
    void release()
    {
        close();
        if (cancel) cancel->store(true);
        loading = {};
        cancel.reset();
        pcm.reset();
        cachedTicks = length = 0;
    }
    bool prepare(unsigned ticks)
    {
        if (ticks == cachedTicks && (pcm || loading.valid())) return true;
        release();
        for (auto &cue : outputs::catalog)
        {
            if (cue.ticks != ticks) continue;
            try
            {
                cachedTicks = ticks;
                length = ticks * perTick + 2 * rate;
                cancel = std::make_shared<std::atomic<bool>>(false);
                loading = std::async(std::launch::async, decode, outputs::folder() + cue.file, length, cancel);
                return true;
            }
            catch (...) { return false; }
        }
        return false;
    }
    bool start(unsigned ticks, HANDLE completion)
    {
        close();
        if (!prepare(ticks)) return false;
        try { voice.start(completion); }
        catch (...) { return false; }
        active = true;
        return true;
    }
    void pause(bool value) { voice.pause(value); }
    unsigned position() const { return played; }
    // Queued samples still belong to the old timeline. Begin the new
    // marker at the first unsubmitted sample, including while paused.
    bool branch(unsigned tick)
    {
        if (tick > cachedTicks) return false;
        const unsigned destination = tick * perTick;
        for (auto &b : blocks) b.tag = 0;
        if (destination != next)
        {
            // Preserve the audible continuation even for a second jump
            // during a fade. Forward traversal consumes older tail data
            // before it can be overwritten.
            if (gain || count)
            {
                for (unsigned i = 0; i < overlap; ++i)
                    for (unsigned ch = 0; ch < 2; ++ch)
                        tail[i*2+ch] = sample(i, ch);
                fade = 0;
            }
            next = destination;
        }
        played = destination;
        return true;
    }
private:
    static constexpr unsigned overlap = rate / 4; // 250 ms
    short tail[overlap * 2]{};
    unsigned fade = overlap;
    short sample(unsigned i, unsigned ch) const
    {
        const int incoming = pcm && next + i < length ? pcm[2*(next+i)+ch] : 0;
        const unsigned at = fade + i;
        if (at >= overlap) return short(incoming);
        // Complementary smoothstep gains keep identical material at unity
        // and flatten the slope at both ends of the overlap.
        const float x = float(at) / (overlap - 1);
        const float mix = x*x*(3.f - 2.f*x);
        const int outgoing = tail[2*at+ch];
        return short(outgoing + (incoming - outgoing) * mix);
    }
    bool submit(unsigned volume)
    {
        auto &b = blocks[(head + count) % capacity];
        if (next + frames > length) return false;
        const int target = int(volume) * 256;
        for (unsigned i = 0; i < frames; ++i)
        {
            int g = gain + (target - gain) * int(i + 1) / int(frames);
            for (unsigned ch = 0; ch < 2; ++ch)
                b.data[2*i+ch] = short(sample(i, ch) * g / (127 * 256));
        }
        fade = std::min(overlap, fade + frames);
        gain = target;
        next += frames;
        b.tag = next;
        b.ticket = voice.enqueue(b.data,frames,2);
        if (!b.ticket) return false;
        ++count;
        return true;
    }
public:
    bool pending() const { return loading.valid(); }
    bool pump(unsigned volume)
    {
        if (pending())
        {
            if (loading.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return true;
            try { pcm = loading.get(); }
            catch (...) { return false; }
            if (!pcm) return false;
        }
        auto completed = voice.completed();
        while (count && blocks[head].ticket <= completed)
        {
            auto tag = blocks[head].tag;
            if (tag) played = unsigned(tag);
            head = (head + 1) % capacity;
            --count;
        }
        while (count < capacity)
            if (!submit(volume)) return false;
        return true;
    }
};
using Stream = Recording<playback::Voice>;
}
