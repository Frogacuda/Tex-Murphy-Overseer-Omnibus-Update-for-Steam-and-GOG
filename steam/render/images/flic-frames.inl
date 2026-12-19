#include "flic-runs.inl"

extern "C" void __fastcall CopyFlicPixels(P self, void *, P pixels)
{
    P canvas = at<P>(self, 0x9c);
    P saved = raster::state(canvas).source;
    BindCanvasSource(canvas, nullptr, at<P>(self, 0x98));
    Pixel *to = raster::point(canvas, at<int>(self, 0x90), at<int>(self, 0x94));
    int width = at<unsigned short>(self, 12);
    for (int y = 0; y < at<unsigned short>(self, 14); ++y) {
        SpriteScan(canvas, nullptr, &to, reinterpret_cast<Pixel *>(pixels), to, width);
        to = raster::advance(canvas, 16, to, width);
        pixels += width;
    }
    BindCanvasSource(canvas, nullptr, saved);
}

namespace flicFrames
{
static void decode(P self, P frame, P target, bool paletteOnly)
{
    using views::invoke;
    P canvas = at<P>(self, 0x9c);
    P saved = nullptr;
    if (target) {
        saved = raster::state(canvas).pixels;
        raster::state(canvas).pixels = at<P>(target, 0x44);
    }
    unsigned length = at<unsigned>(frame, 0);
    unsigned offset = 16;
    for (int i = 0; i < at<short>(frame, 6); ++i) {
        if (offset > length || length - offset < 6) break;
        P chunk = frame + offset;
        unsigned size = at<unsigned>(chunk, 0);
        if (size < 6 || size > length - offset) break;
        offset += size;
        int type = at<unsigned short>(chunk, 4);
        P data = chunk + 6;
        if (type == 4 || type == 11) {
            if (paletteOnly || (!at<int>(self, 0x3dc) && at<int>(self, 0x88)))
                palettePackets(self, data, chunk + size, type == 4 ? 2 : 0);
            continue;
        }
        if (paletteOnly) continue;
        unsigned zoom = at<unsigned>(self, 0x3bc);
        switch (type) {
        case 7: case 19:
            at<int>(self, 0x3d4) = type == 19;
            drawRuns(self, data, chunk + size, zoom != 256, true);
            break;
        case 15:
            if (zoom >= 256) drawRuns(self, data, chunk + size, zoom > 256, false);
            break;
        case 16:
            if (unsigned(at<unsigned short>(self, 12)) * at<unsigned short>(self, 14) <= size - 6)
                CopyFlicPixels(self, nullptr, data);
            break;
        }
    }
    if (target) raster::state(canvas).pixels = saved;
}

static void next(P self, bool paletteOnly)
{
    if (!at<int>(self, 0x3ec)) return;
    bool memory = at<int>(self, 0x3ac) != 0;
    bool embedded = at<int>(self, 0x3d0) != 0;
    P frame = at<P>(self, 0x3a8);
    P files = gameAbi::slot(gameSlot::packReader);
    P file = at<P>(self, 0x84);
    auto read = [&](P out, int size) {
        return views::invoke<int>(gameEntry::readStream, files, file, out, size) == size;
    };
    unsigned capacity = unsigned(at<unsigned short>(self, 12)) * at<unsigned short>(self, 14) + 0x1bbe;
    if (memory) {
        unsigned offset = at<unsigned>(self, 0x3b0);
        unsigned length = at<unsigned>(self, 4);
        if (offset > length || length - offset < 16) return;
        capacity = length - offset;
        frame += offset;
    }
    else {
        if (embedded) views::invoke(gameEntry::seekStream, files, file, at<int>(self, 0x3b8), 0);
        if (!read(frame, 16)) return;
    }
    int size = at<int>(frame, 0);
    if (at<unsigned short>(frame, 4) != 0xf1fa || size < 16 || unsigned(size) > capacity) return;
    if (size > 16) {
        if (!memory && !read(frame + 16, size - 16)) return;
        if (!memory && embedded) at<int>(self, 0x3b8) += size;
        decode(self, frame, nullptr, paletteOnly);
    } else if (embedded) at<int>(self, 0x3b8) += size;
    if (memory) at<int>(self, 0x3b0) += size;
    ++at<int>(self, 0x88);
}
}

extern "C" void __fastcall DecodeFlicFrame(P self, void *, P frame, P target)
{
    flicFrames::decode(self, frame, target, false);
}

extern "C" void __fastcall DecodeFlicPalette(P self, void *, P frame, P target)
{
    if (at<int>(self, 0x3ec)) flicFrames::decode(self, frame, target, true);
}

extern "C" P __fastcall NextFlicFrame(P self, void *)
{
    flicFrames::next(self, false);
    return self;
}

extern "C" int __fastcall NextFlicPalette(P self, void *)
{
    flicFrames::next(self, true);
    return 0;
}

extern "C" P __fastcall SeekFlicFrame(P self, void *, int index)
{
    if (!at<int>(self, 0x3ec)) return self;
    int &current = at<int>(self, 0x88);
    if (current > index) {
        int first = at<unsigned short>(self, 8) == 0xaf12 ? at<int>(self, 0x54) : 128;
        if (at<int>(self, 0x3ac)) at<int>(self, 0x3b0) = first;
        else {
            P files = gameAbi::slot(gameSlot::packReader);
            P file = at<P>(self, 0x84);
            bool embedded = at<int>(self, 0x3d0) != 0;
            if (embedded) first += at<int>(self, 0x3b4);
            views::invoke(gameEntry::seekStream, files, file, first, 0);
            if (embedded) at<int>(self, 0x3b8) = views::invoke<int>(0x49f694, files, file);
        }
        current = 0;
    }
    while (current < index) {
        int before = current;
        at<gameAbi::Method<void, int>>(at<P>(self, 0), 4)(self, 0);
        if (current <= before) break; // Truncated frames cannot advance a seek.
    }
    return self;
}

extern "C" int __fastcall LoadSequenceView(P self, void *, const char *name, int mode, P list,
                                            unsigned char flags, P owner, int style, int last)
{
    at<int>(self, 0) = 0;
    at<P>(self, 0xa5) = owner;
    at<int>(self, 0xb1) = *game<int *>(0x594054);
    at<int>(self, 0x88) = at<int>(self, 0x9c) = -1;
    at<int>(self, 0x94) = 0;
    at<int>(self, 0x8c) = last + 1;
    at<P>(self, 0xa0) = list;
    if (list) at<int>(list, 0x94) = style;
    self[0xa4] = flags;
    std::snprintf(reinterpret_cast<char *>(self + 8), 128, "%s", name);
    return at<int>(self, 0) = views::invoke<int>(0x48dbbd, self, name, mode);
}
