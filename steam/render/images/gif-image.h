#pragma once
#include "../../game/gif.h"
#include <cstring>
#include <vector>

namespace gif_image
{
using Byte = unsigned char;
struct Image
{
    int width, height, colors, aspect;
    Byte palette[768];
};
struct Functions
{
    void (__cdecl *palette)(int, Byte *);
    void (__cdecl *extension)();
    void (__cdecl *begin)();
    void (__cdecl *row)(Byte *);
};

inline bool blocks(const Byte *p, const Byte *end)
{
    while (p < end)
    {
        unsigned count = *p++;
        if (!count) return true;
        if (end - p < count) return false;
        p += count;
    }
    return false;
}

// The game reads only the first image. A local palette replaces the
// global table, and a smaller table still occupies a 256-entry surface.
inline bool header(GifDecoder &state, Image &image, Byte *data, unsigned length, Functions fn)
{
    if (!data || length < 13 || data[0]!='G' || data[1]!='I' || data[2]!='F') return false;
    auto end = data + length;
    state.input = data + 13;
    image.aspect = data[12];
    auto table = [&](unsigned flags) {
        if (!(flags & 128)) return true;
        int count = 2 << (flags & 7);
        if (end - state.input < 3 * count) return false;
        fn.palette(count, image.palette);
        return true;
    };
    if (!table(data[10])) return false;
    while (state.input < end)
    {
        unsigned tag = *state.input++;
        if (tag == 0x3b) return false;
        if (tag == 0x21)
        {
            if (state.input == end || !blocks(state.input+1, end)) return false;
            fn.extension();
            continue;
        }
        if (tag != 0x2c) continue;
        auto desc = state.input;
        if (end - desc < 9) return false;
        state.input += 9;
        if (!table(desc[8]) || state.input == end) return false;
        image.width = state.imageWidth = desc[4] | (desc[5] << 8);
        image.height = state.imageHeight = desc[6] | (desc[7] << 8);
        image.colors = 256;
        state.reserved = desc[8] & 64;
        state.depth = *state.input++;
        return state.depth >= 2 && state.depth < 12 && image.width && image.height &&
               image.width <= 0x7fffffff / image.height && blocks(state.input, end);
    }
    return false;
}

inline void rows(GifDecoder &state, Byte *out, Functions fn)
{
    fn.begin();
    // Write each pass directly into the destination in display order.
    constexpr int first[] = {0, 4, 2, 1}, stride[] = {8, 8, 4, 2};
    int passes = state.reserved ? 4 : 1;
    for (int pass = 0; pass < passes; ++pass)
        for (int y = first[pass]; y < state.imageHeight; y += passes == 1 ? 1 : stride[pass])
            fn.row(out + y * state.imageWidth);
}

// A pack supplies a complete, single-frame indexed image. Borrow the game's
// dictionary buffers after the original decode, keeping its output intact.
inline bool overlay(GifDecoder &state, Functions fn, std::vector<Byte> &data,
                    int w, int h, Byte *pixels, Byte *palette)
{
    if (data.size()<781 || (std::memcmp(data.data(),"GIF87a",6) &&
        std::memcmp(data.data(),"GIF89a",6)) || (data[10]&135)!=135 ||
        (data[6]+256*data[7])!=w || (data[8]+256*data[9])!=h) return false;
    Image replacement{};
    struct Restore {
        GifDecoder &current, saved;
        ~Restore() { current=saved; }
    } restore{state,state};
    if (!header(state,replacement,data.data(),unsigned(data.size()),fn) ||
        replacement.width!=w || replacement.height!=h || state.depth>8) return false;
    auto p=state.input; // header has checked every sub-block length
    while (*p) p+=1+*p;
    if (data.data()+data.size()-p!=2 || p[1]!=0x3b) return false;
    std::vector<Byte> decoded(size_t(w)*h);
    rows(state,decoded.data(),fn);
    if (state.done || state.stack!=state.base) return false;
    std::memcpy(pixels,decoded.data(),decoded.size());
    std::memcpy(palette,replacement.palette,768);
    return true;
}
}
