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
        left += raster::state(canvas).originX;
        right += raster::state(canvas).originX;
        top += raster::state(canvas).originY;
        bottom += raster::state(canvas).originY;
    }
};

static void scale(P canvas, int x, int y)
{
    auto inverse = [](int value) { return value ? int(0x100000000LL / value) : 0; };
    raster::state(canvas).scaleX = x;
    raster::state(canvas).scaleY = y;
    int step = raster::state(canvas).inverseX = inverse(x);
    raster::state(canvas).inverseY = inverse(y);
    raster::state(canvas).step = step >> 16;
    raster::state(canvas).fraction = unsigned(step) << 16;
}

// Format-specific traversal includes the bit position of monochrome canvases.
static Pixel *advance(P canvas, int slot, Pixel *pixel, int count)
{
    using Step = Pixel **(__thiscall *)(P, Pixel **, Pixel *, int);
    Pixel *out{};
    return *at<Step>(raster::state(canvas).methods, slot)(canvas, &out, pixel, count);
}

// All transfers, including indexed artwork, use the same format conversion,
// color key and alpha handling. Restore the caller's source and sampling steps.
struct Transfer {
    P canvas, previous;
    int sx, sy;
    Transfer(P dst, P src, int x = 65536, int y = 65536)
        : canvas(dst), previous(raster::state(dst).source), sx(raster::state(dst).scaleX), sy(raster::state(dst).scaleY)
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
    x += raster::state(self).originX;
    y += raster::state(self).originY;
    Region dst{x, y, x + area.width() - 1, y + area.height() - 1};
    if (!dst.clip(self)) return;
    Transfer transfer(self, source);
    Pixel *to = point(self, dst.left, dst.top);
    Pixel *from = point(source, area.left, flip ? area.bottom - (dst.top - y) : area.top + dst.top - y);
    if (dst.left > x) from = advance(source, 12, from, dst.left - x);
    int stride = raster::state(source).stride;
    if (flip) stride = -stride;
    for (int row = 0; row < dst.height(); ++row) {
        if (flip || rows == Rows::Artwork) at<int>(self, 0xe4) = 0;
        Scan(self, nullptr, &to, from, to, dst.width());
        if (row + 1 == dst.height() && flip) break;
        if (rows != Rows::Region) from = reinterpret_cast<Pixel *>(reinterpret_cast<P>(from) + stride);
        else from = advance(source, 16, raster::state(self).nextSource, dst.width());
        to = advance(self, 16, to, dst.width());
    }
}

// New artwork canvases have identical dimensions and zero origins. Some
// resources store the bottom row first, which only changes the row stride.
static P artwork(P screen, P source, bool flip)
{
    if (!source) return nullptr;
    int width = raster::state(source).width, height = raster::state(source).height;
    using Create = gameAbi::Method<P, int, int>;
    P result = at<Create>(at<P>(screen, 0), 0x1c)(screen, width, height);
    if (result && at<P>(result, 0x44) && *game<int *>(0x5420d4))
        copy(result, 0, 0, source, {0, 0, width-1, height-1}, flip ? Rows::BottomUp : Rows::Artwork);
    return result;
}
}

extern "C" void __fastcall BlitCanvas(P self, void *, int x, int y, P source)
{
    if (!raster::state(self).pixels || !source || source == self) return;
    raster::copy(self, x, y, source, {0, 0, raster::state(source).width-1, raster::state(source).height-1}, raster::Rows::Whole);
}

extern "C" void __fastcall CopyCanvasRegion(P self, void *, int x, int y, P source, raster::Region area)
{
    if (!*game<int *>(0x5420d4) || !raster::state(self).pixels || !source || source == self) return;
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
    if (!*game<int *>(0x5420d4) || !raster::state(self).pixels || !source || source == self) return;
    const bool flip = src.top > src.bottom;
    Region visible = dest, area = src;
    visible.translate(self);
    area.translate(source);
    const int sw = area.width(), sh = area.height();
    const int dw = visible.width(), dh = visible.height();
    if (!visible.clip(self) || !area.clip(source)) return;
    if (sw == dw && sh == dh && area.width() == sw && area.height() == sh &&
        dest.left <= dest.right && dest.top <= dest.bottom &&
        !raster::state(self).originX && !raster::state(self).originY && !raster::state(source).originY) {
        copy(self, dest.left, dest.top, source, area, flip ? Rows::BottomUp : Rows::Artwork);
        return;
    }

    Transfer transfer(self, source, int(65536LL * dw / sw), int(65536LL * dh / sh));
    int x = area.left + int(1LL * std::max(0, visible.left - dest.left) * sw / dw);
    if (x > area.right) return;
    // Keep inclusive edge coordinates from sampling an extra column at a
    // panel edge. Horizontal stepping itself belongs to the scan converter.
    int count = visible.width();
    int step = raster::state(self).inverseX;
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
    if (!raster::state(self).pixels || !*game<int *>(0x5420d4) || !area.clip(self)) return nullptr;
    using Create = gameAbi::Method<P, int, int>;
    P result = at<Create>(raster::state(self).methods, 0x1c)(self, area.width(), area.height());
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
    if (raster::state(self).filled) {
        raster::Region area{x, y, right, bottom};
        area.translate(self);
        if (!area.clip(self)) return;
        Pixel *row = raster::point(self, area.left, area.top);
        for (int line = 0; line < area.height(); ++line) {
            Scan(self, nullptr, &row, row, row, area.width());
            row = raster::advance(self, 16, row, area.width());
        }
    } else {
        int savedX = raster::state(self).penX, savedY = raster::state(self).penY;
        raster::state(self).penX = x;
        raster::state(self).penY = y;
        CanvasLineTo(self, nullptr, right, y);
        CanvasLineTo(self, nullptr, right, bottom);
        CanvasLineTo(self, nullptr, x, bottom);
        CanvasLineTo(self, nullptr, x, y);
        raster::state(self).penX = savedX;
        raster::state(self).penY = savedY;
    }
}
