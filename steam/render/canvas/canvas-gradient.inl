namespace gradients {
enum Mode { Vertical = 1, Horizontal = 2, Diagonal = 4, Reflected = 8 };

struct Channel {
    float value, step;
    int mask, carry = 0;

    Channel(int from, int to, int span, int maskBits)
        : value(float(from)), step(span ? float(to - from) / span : 0), mask(maskBits) {}

    int sample(bool reflected, bool reverse)
    {
        int color = int(value);
        if (reflected && value - color > 0.5f) ++color;
        color += carry;
        if (unsigned(color) > 255) color = 255;
        // Feed discarded low bits into the next RGB555 or RGB565 sample.
        carry = color & mask;
        value += reverse ? -step : step;
        return color;
    }
};

struct Color {
    int r, g, b;
    Color(unsigned rgb, bool swap)
        : r((rgb >> 16) & 255), g((rgb >> 8) & 255), b(rgb & 255)
    {
        if (swap) std::swap(r, b);
    }
    unsigned packed() const { return (r << 16) | (g << 8) | b; }
};
}

extern "C" void __fastcall FillCanvasGradient(P canvas, void *, raster::Region box,
                                              unsigned first, unsigned last, int flags)
{
    using namespace gradients;
    int depth = raster::state(canvas).bits;
    bool swap = *game<unsigned char *>(0x585180) != 0;
    Color a(first, swap), b(last, swap);
    if (depth == 8) {
        SelectCanvasRaster(canvas, nullptr, 0, -1);
        actionIcons::rgb(canvas, (a.r+b.r)/2, (a.g+b.g)/2, (a.b+b.b)/2);
        raster::state(canvas).filled = 1;
        views::invoke(gameEntry::drawCanvasRectangle, canvas, box);
        return;
    }
    if (box.right < box.left || box.bottom < box.top || !(flags & 15)) return;
    int width = box.width(), height = box.height();
    bool diagonal = (flags & Diagonal) != 0;
    bool reflected = !diagonal && (flags & Reflected);
    bool vertical = !diagonal && !reflected && !(flags & Horizontal);
    int span = diagonal ? width + height - 2 : vertical ? height - 1 : width - 1;
    int low = depth == 15 || depth == 16 ? 7 : 0;
    Channel red(a.r, b.r, span, low), green(a.g, b.g, span, depth == 16 ? 3 : low),
            blue(a.b, b.b, span, low);
    if (vertical) {
        if (box.left < 0 || box.top < 0 || box.right >= raster::state(canvas).width || box.bottom >= raster::state(canvas).height) return;
        Pixel *dst = raster::point(canvas, box.left, box.top);
        for (int y = 0; y < height && dst; ++y) {
            actionIcons::rgb(canvas, int(red.value), int(green.value), int(blue.value));
            RunCanvasProgram(canvas, nullptr, &dst, dst, dst, width);
            red.value += red.step;
            green.value += green.step;
            blue.value += blue.step;
            if (y + 1 < height) views::dispatch<Pixel **>(canvas, 0x10, &dst, dst, width);
        }
        return;
    }

    // The moving source window supplies each output row from a single ramp.
    int count = diagonal ? span : reflected ? 2 * span : width;
    if (!count) count = 1;
    int oldMode = canvas[0x5e] >> 4;
    P ramp = views::dispatch<P>(canvas, 0x1c, count, 1);
    if (!ramp) return;
    Pixel *dst = raster::point(ramp, 0, 0);
    for (int x = 0; x < count && dst; ++x) {
        bool reverse = reflected && x >= span;
        actionIcons::rgb(ramp, red.sample(reflected, reverse), green.sample(reflected, reverse),
                         blue.sample(reflected, reverse));
        RunCanvasProgram(ramp, nullptr, &dst, dst, dst, 1);
    }
    float offset = 0, advance = height > 1 ? float(span) / (height - 1) : 0;
    for (int y = 0; y < height; ++y) {
        int start = diagonal ? y : reflected ? int(offset) : 0;
        CopyCanvasRegion(canvas, nullptr, box.left, box.top + y, ramp, {start, 0, start + width - 1, 1});
        offset += advance;
    }
    if (diagonal) {
        Pixel result{};
        views::dispatch<Pixel *>(canvas, 0x2c, &result, b.packed());
        DrawCanvasPixel(canvas, nullptr, &result, box.right, box.bottom);
    }
    if (reflected) SelectCanvasRaster(canvas, nullptr, 0, -1);
    puzzle::dispose(ramp);
    if (reflected) SelectCanvasRaster(canvas, nullptr, oldMode, -1);
}
