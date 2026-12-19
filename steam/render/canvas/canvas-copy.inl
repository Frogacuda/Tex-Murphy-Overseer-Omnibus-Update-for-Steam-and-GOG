#include "../../ui/inclusive-rect.h"
namespace raster
{
struct Region {
    int left, top, right, bottom;
    int width() const { return right - left + 1; }
    int height() const { return bottom - top + 1; }
    bool clip(P canvas)
    {
        *this = intersectInclusive(at<Region>(canvas, 0x20), *this);
        return left != -1 || top != -1 || right != -1 || bottom != -1;
    }
    void translate(P canvas)
    {
        if (left > right) std::swap(left, right);
        if (top > bottom) std::swap(top, bottom);
        left += at<int>(canvas, 0x18);
        right += at<int>(canvas, 0x18);
        top += at<int>(canvas, 0x1c);
        bottom += at<int>(canvas, 0x1c);
    }
};

static void scale(P canvas, int x, int y)
{
    auto inverse = [](int value) { return value ? int(0x100000000LL / value) : 0; };
    at<int>(canvas, 0xa4) = x;
    at<int>(canvas, 0xb0) = y;
    int step = at<int>(canvas, 0xac) = inverse(x);
    at<int>(canvas, 0xb8) = inverse(y);
    at<int>(canvas, 0xe0) = step >> 16;
    at<unsigned>(canvas, 0xdc) = unsigned(step) << 16;
}

// Format-specific traversal includes the bit position of monochrome canvases.
static Pixel *advance(P canvas, int slot, Pixel *pixel, int count)
{
    using Step = Pixel **(__thiscall *)(P, Pixel **, Pixel *, int);
    Pixel *out{};
    return *at<Step>(at<P>(canvas, 0), slot)(canvas, &out, pixel, count);
}

// All transfers, including indexed artwork, use the same format conversion,
// color key and alpha handling. Restore the caller's source and sampling steps.
struct Transfer {
    P canvas, previous;
    int sx, sy;
    Transfer(P dst, P src, int x = 65536, int y = 65536)
        : canvas(dst), previous(at<P>(dst, 0x98)), sx(at<int>(dst, 0xa4)), sy(at<int>(dst, 0xb0))
    {
        BindCanvasSource(dst, nullptr, src);
        scale(dst, x, y);
    }
    ~Transfer()
    {
        BindCanvasSource(canvas, nullptr, previous);
        scale(canvas, sx, sy);
    }
};

enum class Rows { Region, Whole, Artwork, BottomUp };

static void copy(P self, int x, int y, P source, Region area, Rows rows)
{
    bool flip = rows == Rows::BottomUp;
    x += at<int>(self, 0x18);
    y += at<int>(self, 0x1c);
    Region dst{x, y, x + area.width() - 1, y + area.height() - 1};
    if (!dst.clip(self)) return;
    Transfer transfer(self, source);
    Pixel *to = point(self, dst.left, dst.top);
    Pixel *from = point(source, area.left, flip ? area.bottom - (dst.top - y) : area.top + dst.top - y);
    if (dst.left > x) from = advance(source, 12, from, dst.left - x);
    int stride = at<int>(source, 0x14);
    if (flip) stride = -stride;
    for (int row = 0; row < dst.height(); ++row) {
        if (flip || rows == Rows::Artwork) at<int>(self, 0xe4) = 0;
        Scan(self, nullptr, &to, from, to, dst.width());
        if (row + 1 == dst.height() && flip) break;
        if (rows != Rows::Region) from = reinterpret_cast<Pixel *>(reinterpret_cast<P>(from) + stride);
        else from = advance(source, 16, at<Pixel *>(self, 0xec), dst.width());
        to = advance(self, 16, to, dst.width());
    }
}

// New artwork canvases have identical dimensions and zero origins. Some
// resources store the bottom row first, which only changes the row stride.
static P artwork(P screen, P source, bool flip)
{
    if (!source) return nullptr;
    int width = at<int>(source, 8), height = at<int>(source, 12);
    using Create = P(__thiscall *)(P, int, int);
    P result = at<Create>(at<P>(screen, 0), 0x1c)(screen, width, height);
    if (result && at<P>(result, 0x44) && *game<int *>(0x5420d4))
        copy(result, 0, 0, source, {0, 0, width-1, height-1}, flip ? Rows::BottomUp : Rows::Artwork);
    return result;
}
}

extern "C" void __fastcall BlitCanvas(P self, void *, int x, int y, P source)
{
    if (!at<P>(self, 0x44) || !source || source == self) return;
    raster::copy(self, x, y, source, {0, 0, at<int>(source, 8)-1, at<int>(source, 12)-1}, raster::Rows::Whole);
}

extern "C" void __fastcall CopyCanvasRegion(P self, void *, int x, int y, P source, raster::Region area)
{
    if (!*game<int *>(0x5420d4) || !at<P>(self, 0x44) || !source || source == self) return;
    auto clipped = area;
    clipped.translate(source);
    if (!clipped.clip(source)) return;
    if (clipped.left > area.left) x += clipped.left - area.left;
    if (clipped.top > area.top) y += clipped.top - area.top;
    raster::copy(self, x, y, source, clipped, raster::Rows::Region);
}

// Scale within a logical canvas only. The compositor handles presentation
// at the monitor resolution after all controls have painted their contents.
extern "C" void __fastcall StretchCanvasRegion(P self, void *, raster::Region dest,
                                              P source, raster::Region src)
{
    using namespace raster;
    if (!*game<int *>(0x5420d4) || !at<P>(self, 0x44) || !source || source == self) return;
    const bool flip = src.top > src.bottom;
    Region visible = dest, area = src;
    visible.translate(self);
    area.translate(source);
    const int sw = area.width(), sh = area.height();
    const int dw = visible.width(), dh = visible.height();
    if (!visible.clip(self) || !area.clip(source)) return;
    if (sw == dw && sh == dh && area.width() == sw && area.height() == sh &&
        dest.left <= dest.right && dest.top <= dest.bottom &&
        !at<int>(self, 0x18) && !at<int>(self, 0x1c) && !at<int>(source, 0x1c)) {
        copy(self, dest.left, dest.top, source, area, flip ? Rows::BottomUp : Rows::Artwork);
        return;
    }

    Transfer transfer(self, source, int(65536LL * dw / sw), int(65536LL * dh / sh));
    int x = area.left + int(1LL * std::max(0, visible.left - dest.left) * sw / dw);
    if (x > area.right) return;
    // Keep inclusive edge coordinates from sampling an extra column at a
    // panel edge. Horizontal stepping itself belongs to the scan converter.
    int count = visible.width();
    int step = at<int>(self, 0xac);
    if (step > 0)
        count = int(std::min<long long>(count, (65536LL * (area.right - x + 1) + step - 1) / step));

    int direction = flip ? -1 : 1;
    int y = src.top + direction * int(1LL * std::max(0, visible.top - dest.top) * sh / dh);
    int advanceRows = direction * (sh / dh);
    int remainder = sh % dh;
    int phase = advanceRows / 2;
    for (int row = visible.top; row <= visible.bottom; ++row) {
        if (y >= area.top && y <= area.bottom) {
            Pixel *to = point(self, visible.left, row);
            Pixel *from = point(source, x, y);
            at<int>(self, 0xe4) = 0;
            Scan(self, nullptr, &to, from, to, count);
        }
        y += advanceRows;
        phase += remainder;
        if (phase > dh) {
            phase -= dh;
            y += direction;
        }
    }
}

extern "C" P __fastcall ExtractCanvasRegion(P self, void *, int x, int y, int right, int bottom)
{
    raster::Region area{x, y, right, bottom};
    area.translate(self);
    if (!at<P>(self, 0x44) || !*game<int *>(0x5420d4) || !area.clip(self)) return nullptr;
    using Create = P(__thiscall *)(P, int, int);
    P result = at<Create>(at<P>(self, 0), 0x1c)(self, area.width(), area.height());
    if (!result) return nullptr;
    Pixel *to = raster::point(result, 0, 0);
    BindCanvasSource(result, nullptr, self);
    raster::scale(result, 65536, 65536);
    Pixel *from = raster::point(self, area.left, area.top);
    for (int row = 0; row < area.height(); ++row) {
        Scan(result, nullptr, &to, from, to, area.width());
        from = raster::advance(self, 16, at<Pixel *>(result, 0xec), area.width());
    }
    BindCanvasSource(result, nullptr, nullptr);
    return result;
}

extern "C" void __fastcall DrawCanvasRectangle(P self, void *, int x, int y, int right, int bottom)
{
    if (at<int>(self, 0x58)) {
        raster::Region area{x, y, right, bottom};
        area.translate(self);
        if (!area.clip(self)) return;
        Pixel *row = raster::point(self, area.left, area.top);
        for (int line = 0; line < area.height(); ++line) {
            Scan(self, nullptr, &row, row, row, area.width());
            row = raster::advance(self, 16, row, area.width());
        }
    } else {
        int savedX = at<int>(self, 0x4c), savedY = at<int>(self, 0x50);
        at<int>(self, 0x4c) = x;
        at<int>(self, 0x50) = y;
        CanvasLineTo(self, nullptr, right, y);
        CanvasLineTo(self, nullptr, right, bottom);
        CanvasLineTo(self, nullptr, x, bottom);
        CanvasLineTo(self, nullptr, x, y);
        at<int>(self, 0x4c) = savedX;
        at<int>(self, 0x50) = savedY;
    }
}
