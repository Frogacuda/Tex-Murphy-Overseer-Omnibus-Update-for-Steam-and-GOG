namespace aaText {
// Each character has an eight-byte directory entry. Nonempty rows store
// the left bearing, a sample count and one byte per coverage sample.
template<class Span>
static int layout(P data, P text, int x, int y, raster::Region clip, bool shortcuts,
                  int &underline, int &length, Span span)
{
    while (*text) {
        while (shortcuts && *text == '&') {
            if (!*++text) return x;
            P next = data + 8 * *text;
            underline = x;
            length = next[8] + static_cast<signed char>(next[11]);
        }
        P entry = data + 8 * *text;
        int width = entry[8], rows = entry[9];
        if (*text != ' ' && x <= clip.right && x + width > clip.left) {
            P run = data + 0x804 + at<unsigned>(entry, 4);
            for (int row = 0; row < rows && y + row <= clip.bottom; ++row) {
                int skip = *run++;
                if (skip == width) continue;
                int count = *run++;
                if (y + row >= clip.top) {
                    int first = std::max(0, clip.left - x - skip);
                    int end = std::min(count, clip.right - x - skip + 1);
                    if (end > first) span(x + skip + first, y + row, run + first, end - first);
                }
                run += count;
            }
        }
        x += width + static_cast<signed char>(entry[11]);
        ++text;
        x += static_cast<signed char>(data[8 * *text + 10]);
    }
    return x;
}

// Match the packed channel precision used by offscreen control artwork.
static Pixel weighted(Pixel color, int depth, int level)
{
    if (depth == 15 || depth == 16) {
        int shift = depth == 15 ? 10 : 11;
        return (((color >> shift & 31) * level / 8) << shift) |
               (((color >> 5 & (depth == 15 ? 31 : 63)) * level / 8) << 5) |
               ((color & 31) * level / 8);
    }
    Pixel result = 0;
    for (int bit = 0; bit < 32; bit += 8)
        result |= ((color >> bit & 255) * level / 8) << bit;
    return result;
}
}

extern "C" void __fastcall DrawAntialiasedText(P font, void *, P canvas, P text, int shortcuts)
{
    if (!font || !at<int>(font, 4) || !text || !canvas) return;
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    int depth = raster::state(canvas).bits;
    if (depth != 15 && depth != 16 && depth != 24 && depth != 32) return;
    auto clip = at<raster::Region>(canvas, 0x20);
    clip.left = std::max(0, clip.left);
    clip.top = std::max(0, clip.top);
    clip.right = std::min(clip.right, raster::state(canvas).width - 1);
    clip.bottom = std::min(clip.bottom, raster::state(canvas).height - 1);
    P data = at<P>(font, 0);
    int &x = raster::state(canvas).penX, &y = raster::state(canvas).penY;
    if (!data || y > clip.bottom || y + data[9] <= clip.top) return;
    using Blend = void (__cdecl *)(Pixel, unsigned char, P);
    auto blend = game<Blend>(depth == 15 ? 0x4b45d3 : depth == 16 ? 0x4b46bd :
                             depth == 32 && at<int>(canvas, 0xc8) ? 0x4b4849 : 0x4b47a3);
    Pixel ink[7]{};
    for (int i = 1; i < 7; ++i) ink[i] = aaText::weighted(raster::state(canvas).ink, depth, i);
    int underline = -1, length = 0;
    x = aaText::layout(data, text, x, y, clip, shortcuts != 0, underline, length,
        [&](int column, int row, P samples, int count) {
            Pixel *dst = raster::point(canvas, column, row);
            for (int i = 0; i < count;) {
                unsigned char level = samples[i];
                if (level >= 7) {
                    int start = i++;
                    while (i < count && samples[i] >= 7) ++i;
                    Pixel *next{};
                    Scan(canvas, nullptr, &next, dst, dst, i - start);
                    dst = next;
                } else {
                    if (level) blend(ink[level], level, reinterpret_cast<P>(dst));
                    dst = raster::advance(canvas, 12, dst, 1);
                    ++i;
                }
            }
        });
    if (underline > 0 && length > 0) {
        int end = x, top = y;
        for (int i = 0; i < (data[9] > 24 ? 2 : 1); ++i) {
            x = underline;
            y = top + data[9] - 1 - i;
            CanvasLineTo(canvas, nullptr, x + length - 1, y);
        }
        x = end;
        y = top;
    }
}
