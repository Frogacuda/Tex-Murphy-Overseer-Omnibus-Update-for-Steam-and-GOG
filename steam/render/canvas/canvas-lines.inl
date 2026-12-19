extern "C" void __fastcall CanvasLineTo(P self, void *, int endX, int endY)
{
    if (!raster::state(self).pixels) return;
    int x = raster::state(self).penX, y = raster::state(self).penY;
    raster::state(self).penX = endX;
    raster::state(self).penY = endY;
    x += raster::state(self).originX;
    endX += raster::state(self).originX;
    y += raster::state(self).originY;
    endY += raster::state(self).originY;
    if (!views::invoke<int>(0x4ae327, self, &x, &endX, &y, &endY)) return;

    unsigned pattern = raster::state(self).linePattern;
    int dx = std::abs(endX - x), dy = std::abs(endY - y);
    Pixel *out{};
    if (!dy && pattern == 0xffff) {
        auto start = raster::point(self, (std::min)(x, endX), y);
        Scan(self, nullptr, &out, start, start, dx + 1);
        return;
    }
    if (!dx && pattern == 0xffff && y > endY) std::swap(y, endY);
    int sx = x < endX ? 1 : -1, sy = y < endY ? 1 : -1;
    bool horizontal = dx > dy;
    int major = horizontal ? dx : dy, minor = horizontal ? dy : dx;
    int error = 2 * minor - major;
    // The first pattern bit applies at the clipped start. Include both
    // endpoints and advance the minor axis on an exact half-pixel tie.
    for (int i = 0; i <= major; ++i) {
        if (pattern & (1u << (i & 15))) {
            Pixel *pixel = raster::point(self, x, y);
            Scan(self, nullptr, &out, pixel, pixel, 1);
        }
        if (horizontal || error >= 0) x += sx;
        if (!horizontal || error >= 0) y += sy;
        if (error >= 0) error -= 2 * major;
        error += 2 * minor;
    }
}

namespace raster
{
static int copyGlyph(P self, P font, unsigned code, int x, int y)
{
    int width = font[0x218 + code], height = at<short>(font, 0x13);
    int start = at<unsigned short>(font, 0x18 + 2 * code);
    if (width && height > 0)
        views::invoke(gameEntry::copyCanvasRegion, self, x, y, at<P>(font, 0x31d), start, 0, start + width - 1, height - 1);
    return width;
}
}

extern "C" void __fastcall CopyBitmapText(P self, void *, int x, int y, P text)
{
    P font = raster::state(self).font;
    if (!font || !text) return;
    *game<unsigned *>(0x543d00) = raster::state(self).ink;
    for (; *text; ++text) x += raster::copyGlyph(self, font, *text, x, y);
}

extern "C" void __fastcall CopyBitmapLabel(P self, void *, P text, int enabled)
{
    P font = raster::state(self).font;
    if (!font || !text || !enabled) return;
    bool mark = false;
    int &x = raster::state(self).penX, &y = raster::state(self).penY;
    for (; *text; ++text) {
        if (*text == '&') {
            mark = true;
            continue;
        }
        int width = raster::copyGlyph(self, font, *text, x, y);
        if (mark) {
            int oldX = x, oldY = y;
            y += at<short>(font, 0x13) - 1;
            CanvasLineTo(self, nullptr, x + width - 2, y);
            x = oldX;
            y = oldY;
            mark = false;
        }
        x += width;
    }
}
