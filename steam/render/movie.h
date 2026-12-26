#pragma once
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
namespace dvd
{
constexpr int rate = 180000, field = 3003;
// Keep source timestamps in 180 kHz units, advance 60 fields per wall second.
constexpr int wallRate = field * 60;
static_assert(wallRate * 1000 == rate * 1001);

// 2:12.355 at 60 fields/sec, stored in source ticks like picture timestamps.
constexpr int64_t introDialogue = 23847724;
inline const char *fileName(const char *path)
{
    const char *name = path;
    for (int i = 0; i < 128; ++i) {
        if (!path[i]) return name;
        if (path[i] == '/' || path[i] == '\\') name = path + i + 1;
    }
    return "";
}

enum class Skip { none, dialogue, end };
inline Skip skipAction(const char *path, int64_t position, int keys, int &held)
{
    // A held key must not skip the dialogue on the next timer poll.
    held &= keys;
    if (!(keys & ~held)) return Skip::none;
    if (position < 0 || position >= introDialogue || _stricmp(fileName(path), "C01.022"))
        return Skip::end;
    held = keys;
    return Skip::dialogue;
}
struct Picture
{
    int64_t pts;
    bool progressive, top;
    int repeat;
    int fields() const
    {
        return 2 + repeat;
    }
    // -1 selects the intact progressive frame. Repeats extend its hold time.
    int parity(int index) const
    {
        return progressive ? -1 : ((top ? 0 : 1) ^ (index & 1));
    }
};
// Normalize the STILLS.LS notebook JPEGs to DVD presentation colors.
// Frames returned by draw() are already normalized.
uint32_t gradeStill(uint32_t rgba);
struct Stream
{
    struct Impl;
    std::unique_ptr<Impl> p;
    Stream();
    ~Stream();
    void open(const std::string &path);
    void run();
    void pause();
    void volume(int gain);
    void seek(int64_t time);
    bool tick();
    bool draw(uint32_t *pixels, unsigned pitch);
    int mode() const;
    int64_t now() const;
};
} // namespace dvd
