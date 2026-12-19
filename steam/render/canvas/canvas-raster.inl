#include "canvas-span.inl"

namespace raster {
static Pixel *point(P canvas, int x, int y)
{
    Pixel *pixel{};
    using Address = Pixel **(__thiscall *)(P, Pixel **, int, int);
    return *at<Address>(raster::state(canvas).methods, 4)(canvas, &pixel, x, y);
}
}

extern "C" Pixel **__fastcall RunCanvasProgram(P canvas, void *, Pixel **out, Pixel *src, Pixel *dst, unsigned count)
{
    if (count && (dst || raster::state(canvas).bits==1)) {
        raster::drawSpan(canvas,src,dst,count);
        raster::state(canvas).nextSource = src;
        raster::state(canvas).phaseX = at<int>(canvas, 0xe4) >> 16;
    }
    *out = dst;
    return out;
}

extern "C" int __fastcall SelectCanvasRaster(P self, void *, int mode, int amount)
{
    auto &flags = raster::state(self).flags;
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
        int bits = raster::state(source).bits;
        P palette = raster::state(source).palette;
        if (bits == 8 || (bits == 16 && palette)) raster::state(self).sourcePalette = palette;
        raster::state(self).sourcePixels = raster::state(source).pixels;
        unsigned w = at<unsigned>(source, 8), h = at<unsigned>(source, 12);
        raster::state(self).wrapX = (w & (w - 1)) ? ~0u : w - 1;
        if (!(h & (h - 1))) raster::state(self).wrapY = h - 1;
        else raster::state(self).wrapX = ~0u;
        switch (bits) {
        case 1: kind = 1; break;
        case 8: kind = 2; break;
        case 15: kind = 3; break;
        case 16: kind = palette ? 5 : 4; break;
        case 24: kind = 6; break;
        case 32: kind = 7; break;
        }
    }
    auto &flags = raster::state(self).flags;
    flags = static_cast<unsigned short>((flags & ~7) | kind);
    SelectCanvasRaster(self, nullptr, (flags >> 4) & 15, -1);
    raster::state(self).source = source;
}

extern "C" void __fastcall ClearCanvasPixels(P self, void *)
{
    Pixel *row = raster::point(self, 0, 0);
    unsigned pen = raster::state(self).ink;
    int previous = SelectCanvasRaster(self, nullptr, 0, -1);
    P source = raster::state(self).source;
    BindCanvasSource(self, nullptr, nullptr);
    raster::state(self).ink = 0;
    int width = raster::state(self).width;
    using Advance = Pixel **(__thiscall *)(P, Pixel **, Pixel *, int);
    for (int y = 0; y < raster::state(self).height; ++y) {
        Pixel *end = row;
        Scan(self, nullptr, &end, row, row, width);
        row = *at<Advance>(raster::state(self).methods, 16)(self, &row, end, width);
    }
    raster::state(self).ink = pen;
    SelectCanvasRaster(self, nullptr, previous, -1);
    BindCanvasSource(self, nullptr, source);
}

static unsigned *plotPixel(P self, unsigned *out, int x, int y, bool readPrevious)
{
    x += raster::state(self).originX;
    y += raster::state(self).originY;
    RECT &clip = at<RECT>(self, 0x20);
    *out = ~0u;
    if (raster::state(self).pixels && x >= clip.left && x <= clip.right && y >= clip.top && y <= clip.bottom) {
        Pixel *pixel = raster::point(self, x, y);
        if (readPrevious) {
            using Read = unsigned *(__thiscall *)(P, unsigned *, Pixel *);
            *out = *at<Read>(raster::state(self).methods, 0x14)(self, out, pixel);
        }
        Pixel *end = pixel;
        Scan(self, nullptr, &end, pixel, pixel, 1);
    }
    return out;
}

extern "C" unsigned *__fastcall DrawPenPixel(P self, void *, unsigned *out)
{
    return plotPixel(self, out, raster::state(self).penX, raster::state(self).penY, true);
}
extern "C" unsigned *__fastcall DrawCanvasPixel(P self, void *, unsigned *out, int x, int y)
{
    // The point overload discarded the old color and returned stack residue.
    return plotPixel(self, out, x, y, false);
}
