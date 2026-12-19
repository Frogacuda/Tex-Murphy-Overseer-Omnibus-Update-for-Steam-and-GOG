namespace flicFrames {
static void palettePackets(P self, P p, P end, int shift)
{
    if (end - p < 2) return;
    int packets = at<short>(p, 0);
    p += 2;
    P canvas = at<P>(self, 0x9c);
    int bits = raster::state(canvas).bits;
    bool rgb = raster::state(canvas).swapChannels != 0;
    bool padFirst = raster::state(canvas).padFirst != 0;
    int first = 0;
    Pixel table[256]{};
    for (int packet = 0; packet < packets; ++packet) {
        if (end - p < 2) return;
        first += *p++;
        int count = *p++;
        if (!count) count = 256;
        if (first + count > 256 || end - p < 3 * count) return;
        for (int i = 0; i < count; ++i, p += 3) {
            P triple = self + 0xa8 + 3 * (first + i);
            for (int c = 0; c < 3; ++c)
                triple[c] = static_cast<unsigned char>(p[rgb ? c : 2-c] << (2-shift));
            switch (bits) {
            case 8: table[i] = p[0] | (p[1] << 8) | (p[2] << 16); break;
            case 15: case 16: {
                int green = bits == 16 ? 6 : 5;
                table[i] = ((p[0] >> (shift+1)) << (5+green)) |
                           ((p[1] >> (shift+6-green)) << 5) | (p[2] >> (shift+1));
                break;
            }
            case 24: case 32:
                table[i] = (triple[0] | (triple[1] << 8) | (triple[2] << 16)) << (padFirst ? 8 : 0);
                break;
            default: return;
            }
        }
        views::dispatch(at<P>(self, 0x98), 0x44, table, first, count);
        first += count;
    }
}

// BRUN packets use a signed length. The leading packet count is unreliable,
// so each scanline ends when its runs account for the full source width.
template<class Emit>
static bool byteRow(P &p, P end, int width, Emit emit)
{
    if (p >= end) return false;
    ++p;
    while (width > 0) {
        if (p >= end) return false;
        int code = static_cast<signed char>(*p++);
        int n = code < 0 ? -code : code;
        int bytes = code < 0 ? n : 1;
        if (!n || n > width || end - p < bytes) return false;
        emit(p, n, code < 0);
        p += bytes;
        width -= n;
    }
    return true;
}

// SS2 carries changes against the previous frame. A skip leaves pixels
// untouched, while a zero in a keyed run restores the underlying artwork.
template<class Skip, class Emit>
static bool deltaRow(P &p, P end, int width, bool bytes, Skip skip, Emit emit)
{
    if (end-p < 2) return false;
    int packets = at<unsigned short>(p,0);
    p += 2;
    int tail = -1;
    if ((packets & 0xc000) == 0x8000) {
        tail = packets & 255;
        if (end-p < 2) return false;
        packets = at<unsigned short>(p,0);
        p += 2;
    }
    if (packets >= 0x4000) return false;
    int x = 0;
    while (packets--) {
        if (end-p < 2) return false;
        int gap = *p++, code = static_cast<signed char>(*p++);
        int count = code < 0 ? -2*code : code*(bytes ? 1 : 2);
        int length = code < 0 ? 2 : count;
        if (gap + count > width-x || end-p < length) return false;
        if (gap) skip(gap);
        if (code > 0) emit(p,count,true);
        if (code < 0) {
            if (p[0] == p[1]) emit(p,count,false);
            else {
                unsigned char pairs[256];
                for (int i=0; i<count; ++i) pairs[i] = p[i&1];
                emit(pairs,count,true,true);
            }
        }
        p += length;
        x += gap + count;
    }
    if (tail >= 0 && x < width) {
        if (x < width-1) skip(width-1-x);
        unsigned char index = static_cast<unsigned char>(tail);
        emit(&index,1,true,true);
    }
    return true;
}

static void drawRuns(P self, P p, P end, bool zoom, bool delta)
{
    P canvas = at<P>(self, 0x9c), source = at<P>(self, 0x98), background = at<P>(self, 0xa4);
    int left = at<int>(self, 0x90), top = at<int>(self, 0x94);
    int width = at<unsigned short>(self, 12), height = at<unsigned short>(self, 14);
    int limit = raster::state(canvas).width - left;
    constexpr unsigned unit = 65536;
    unsigned dx = zoom ? at<unsigned>(self, 0x3c8) : unit;
    unsigned dy = zoom ? at<unsigned>(self, 0x3cc) : unit;
    if (!dx || !dy || dx > unit || dy > unit || left < 0 || top < 0 || limit <= 0) return;
    int lines = height;
    if (delta) {
        if (end-p < 2) return;
        lines = at<unsigned short>(p,0);
        p += 2;
    }
    P saved = raster::state(canvas).source;
    BindCanvasSource(canvas, nullptr, nullptr);
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    if (zoom) raster::scale(canvas, dx, dy);
    unsigned vertical = 0;
    int threshold = at<int>(self, 0x3e0);
    int skipped = 0;
    for (int y = 0; lines && height && y < raster::state(canvas).height-top; ++y) {
        if (delta && !skipped && end-p >= 2 && (p[1]&0xc0) == 0xc0) {
            skipped = -int(at<short>(p,0));
            p += 2;
        }
        if (skipped) {
            vertical += dy;
            if (vertical >= unit) { vertical -= unit; --height; --skipped; }
            continue;
        }
        P row = p;
        Pixel *dst = raster::point(canvas, left, top + y);
        int x = 0;
        unsigned phase = 0x7fff;
        auto span = [&](P indices, int n, int effect, int adjacent = 0) {
            // Carry the 16.16 fraction between runs, including transparent skips.
            int count = (dx + n * unit - phase) / dx;
            unsigned start = phase;
            phase = (phase + dx * count) & 0xffff;
            count = (std::min)(count, limit - x);
            if (count <= 0) return;
            if (effect == 0 && delta && background) {
                CopyCanvasRegion(canvas,nullptr,left+x,top+y,background,{x,y,x+count-1,y});
                dst = raster::advance(canvas,12,dst,count);
            } else if (effect == 0 || effect == -2) {
                dst = raster::advance(canvas, 12, dst, count);
            } else if (effect > 0) {
                using Shadow = void (__cdecl *)(Pixel *, Pixel *);
                using Edge = void (__cdecl *)(P, unsigned char, Pixel *, unsigned char, Pixel *);
                for (int i = 0; i < count; ++i) {
                    Pixel *under = raster::point(background, x+i, y);
                    if (effect == 1) at<Shadow>(self, 0x3e8)(dst, under);
                    else at<Edge>(self, 0x3e4)(self, static_cast<unsigned char>(effect), dst,
                                               static_cast<unsigned char>(adjacent), under);
                    dst = raster::advance(canvas, 12, dst, 1);
                }
            } else {
                P input = indices ? source : nullptr;
                if (raster::state(canvas).source != input) BindCanvasSource(canvas, nullptr, input);
                if (zoom) {
                    at<unsigned>(canvas, 0xa8) = start;
                    raster::state(canvas).phase = start << 16;
                }
                SpriteScan(canvas, nullptr, &dst, indices ? reinterpret_cast<Pixel *>(indices) : dst, dst, count);
            }
            x += count;
        };
        auto emit = [&](P data, int n, bool literal, bool raw = false) {
            if (!literal) {
                int color = *data;
                if ((!color && (!delta || background)) || (background && color == 1)) return span(nullptr, n, color);
                if (raster::state(canvas).source) BindCanvasSource(canvas, nullptr, nullptr);
                if (raster::state(canvas).bits == 8) views::dispatch(canvas, 0x24, color);
                else raster::state(canvas).ink = at<Pixel *>(source, 0x94)[color];
                return span(nullptr, n, -1);
            }
            if (!background || raw) return span(data, n, -1);
            // Only the edges carry coverage. Interior indices are palette colors.
            int first = 0, last = n;
            if (*data < threshold) {
                while (first < n && data[first] <= 1) {
                    span(nullptr, 1, data[first]);
                    ++first;
                }
                if (first < n && data[first] < threshold) {
                    int neighbor = first + (n == 1 ? 2 : 1);
                    span(nullptr, 1, data[first], neighbor < end-data ? data[neighbor] : 0);
                    ++first;
                }
            }
            if (last > first && data[last-1] < threshold) {
                while (last > first && data[last-1] <= 1) --last;
                if (last > first && data[last-1] < threshold) --last;
            }
            if (last > first) span(data + first, last - first, -1);
            for (int i = last; i < n; ++i) span(nullptr, 1, data[i], i ? data[i-1] : 0);
        };
        bool ok = delta ? deltaRow(p,end,width,at<int>(self,0x3d4)!=0,
                                  [&](int gap) { span(nullptr,gap,-2); },emit)
                        : byteRow(p,end,width,emit);
        if (!ok) break;
        vertical += dy;
        if (vertical < unit) p = row;
        else { vertical -= unit; --height; --lines; }
    }
    BindCanvasSource(canvas, nullptr, saved);
    if (zoom) raster::scale(canvas, unit, unit);
}
}
