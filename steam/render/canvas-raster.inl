#include "canvas-span.inl"

namespace raster {
static Pixel *point(P canvas, int x, int y)
{
    Pixel *pixel{};
    using Address = Pixel **(__thiscall *)(P, Pixel **, int, int);
    return *at<Address>(at<P>(canvas, 0), 4)(canvas, &pixel, x, y);
}
}

extern "C" Pixel **__fastcall RunCanvasProgram(P canvas, void *, Pixel **out, Pixel *src, Pixel *dst, unsigned count)
{
    if (count && (dst || at<int>(canvas,16)==1)) {
        raster::drawSpan(canvas,src,dst,count);
        at<Pixel *>(canvas, 0xec) = src;
        at<int>(canvas, 0xa8) = at<int>(canvas, 0xe4) >> 16;
    }
    *out = dst;
    return out;
}

extern "C" int __fastcall SelectCanvasRaster(P self, void *, int mode, int amount)
{
    auto &flags = at<unsigned short>(self, 0x5e);
    int previous = (flags >> 4) & 15;
    if (amount >= 0 && (mode == 5 || mode == 13 || mode == 7 || mode == 10 || mode == 14))
        at<int>(self, 0xe8) = amount;
    unsigned key = (flags & 0xff0f) | ((mode & 15) << 4);
    flags = static_cast<unsigned short>(key & 0x1fff);
    return previous;
}

extern "C" void __fastcall BindCanvasSource(P self, void *, P source)
{
    int kind = 0;
    if (source) {
        int bits = at<int>(source, 16);
        P palette = at<P>(source, 0x94);
        if (bits == 8 || (bits == 16 && palette)) at<P>(self, 0xf0) = palette;
        at<P>(self, 0xf4) = at<P>(source, 0x44);
        unsigned w = at<unsigned>(source, 8), h = at<unsigned>(source, 12);
        at<unsigned>(self, 0xbc) = (w & (w - 1)) ? ~0u : w - 1;
        if (!(h & (h - 1))) at<unsigned>(self, 0xc0) = h - 1;
        else at<unsigned>(self, 0xbc) = ~0u;
        switch (bits) {
        case 1: kind = 1; break;
        case 8: kind = 2; break;
        case 15: kind = 3; break;
        case 16: kind = palette ? 5 : 4; break;
        case 24: kind = 6; break;
        case 32: kind = 7; break;
        }
    }
    auto &flags = at<unsigned short>(self, 0x5e);
    flags = static_cast<unsigned short>((flags & ~7) | kind);
    SelectCanvasRaster(self, nullptr, (flags >> 4) & 15, -1);
    at<P>(self, 0x98) = source;
}

extern "C" void __fastcall ClearCanvasPixels(P self, void *)
{
    Pixel *row = raster::point(self, 0, 0);
    unsigned pen = at<unsigned>(self, 0x90);
    int previous = SelectCanvasRaster(self, nullptr, 0, -1);
    P source = at<P>(self, 0x98);
    BindCanvasSource(self, nullptr, nullptr);
    at<unsigned>(self, 0x90) = 0;
    int width = at<int>(self, 8);
    using Advance = Pixel **(__thiscall *)(P, Pixel **, Pixel *, int);
    for (int y = 0; y < at<int>(self, 12); ++y) {
        Pixel *end = row;
        Scan(self, nullptr, &end, row, row, width);
        row = *at<Advance>(at<P>(self, 0), 16)(self, &row, end, width);
    }
    at<unsigned>(self, 0x90) = pen;
    SelectCanvasRaster(self, nullptr, previous, -1);
    BindCanvasSource(self, nullptr, source);
}

static unsigned *plotPixel(P self, unsigned *out, int x, int y, bool readPrevious)
{
    x += at<int>(self, 0x18);
    y += at<int>(self, 0x1c);
    RECT &clip = at<RECT>(self, 0x20);
    *out = ~0u;
    if (at<P>(self, 0x44) && x >= clip.left && x <= clip.right && y >= clip.top && y <= clip.bottom) {
        Pixel *pixel = raster::point(self, x, y);
        if (readPrevious) {
            using Read = unsigned *(__thiscall *)(P, unsigned *, Pixel *);
            *out = *at<Read>(at<P>(self, 0), 0x14)(self, out, pixel);
        }
        Pixel *end = pixel;
        Scan(self, nullptr, &end, pixel, pixel, 1);
    }
    return out;
}

extern "C" unsigned *__fastcall DrawPenPixel(P self, void *, unsigned *out)
{
    return plotPixel(self, out, at<int>(self, 0x4c), at<int>(self, 0x50), true);
}
extern "C" unsigned *__fastcall DrawCanvasPixel(P self, void *, unsigned *out, int x, int y)
{
    // The point overload discarded the old color and returned stack residue.
    return plotPixel(self, out, x, y, false);
}
