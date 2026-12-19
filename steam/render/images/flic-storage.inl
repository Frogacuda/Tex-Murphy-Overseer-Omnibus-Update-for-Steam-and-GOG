namespace flicFrames
{
static void release(P self)
{
    if (at<int>(self, 0xa0)) puzzle::dispose(at<P>(self, 0x9c));
    puzzle::dispose(at<P>(self, 0x98));
    if (!at<int>(self, 0x3ac)) {
        if (P buffer = at<P>(self, 0x3a8)) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(buffer);
        if (!at<int>(self, 0x3d0))
            if (auto file = at<ArchiveRecord *>(self, 0x84))
                CloseArchive(gameAbi::slot(gameSlot::packReader), nullptr, file);
    }
    if (at<int>(self, 0x3e0) == 8) game<void(__cdecl *)(int)>(0x4b3fcc)(0);
    at<int>(self, 0x3ec) = 0;
}

static P indexed(int width, int height)
{
    P storage = views::allocate(0xf8);
    return storage ? views::invoke<P>(0x4b7650, storage, width, height) : nullptr;
}

static void selectWriters(P self, P canvas)
{
    unsigned span = 0x486beb, pixel = 0x487215;
    switch (raster::state(canvas).bits) {
    case 15: span = 0x486c18; pixel = 0x4870ed; break;
    case 16: span = 0x486d75; pixel = 0x487124; break;
    case 24: span = 0x486ece; pixel = 0x48717d; break;
    case 32:
        if (raster::state(canvas).padFirst) {
            span = 0x486fe0;
            pixel = 0x4871e8;
        } else {
            span = 0x40c2d0; // SpriteEdge preserves coverage on the UI canvas.
            pixel = 0x4871bb;
        }
        break;
    }
    at<P>(self, 0x3e4) = game<P>(span);
    at<P>(self, 0x3e8) = game<P>(pixel);
}

static P open(P self, const char *name, ArchiveRecord *member, P memory, P canvas, int x, int y, unsigned zoom)
{
    using views::invoke;
    at<P>(self, 0) = game<P>(0x52d928);
    at<int>(self, 0x3ec) = at<int>(self, 0xa0) = at<int>(self, 0xa4) = 0;
    at<int>(self, 0x3ac) = memory != nullptr;
    at<int>(self, 0x3d0) = member != nullptr;
    at<int>(self, 0x3e0) = 1;
    at<int>(self, 0x3d8) = 0;
    at<unsigned>(self, 0x3bc) = zoom;
    std::memset(self + 0xa8, 0, 768);
    at<P>(self, 0x98) = nullptr;
    at<P>(self, 0x3a8) = memory;
    P files = gameAbi::slot(gameSlot::packReader);
    auto file = member;
    if (memory) std::memcpy(self + 4, memory, 128);
    else {
        if (name) file = OpenGameArchive(files, nullptr, name, 0);
        at<ArchiveRecord *>(self, 0x84) = file;
        if (!file) return self;
        if (member) at<int>(self, 0x3b4) = invoke<int>(0x49f694, files, file);
        if (invoke<int>(gameEntry::readStream, files, file, self + 4, 128) != 128) {
            release(self);
            return self;
        }
        if (name) at<const char *>(self, 0x8c) = name;
    }
    unsigned width = at<unsigned short>(self, 12), height = at<unsigned short>(self, 14);
    unsigned scaled = (width * zoom) >> 8;
    unsigned step = scaled ? (width << 16) / scaled : 0;
    if (!step || !height) {
        release(self);
        return self;
    }
    at<int>(self, 0xa0) = !canvas;
    if (!canvas) canvas = indexed(width, height);
    at<P>(self, 0x9c) = canvas;
    at<P>(self, 0x98) = indexed(1, 1);
    if (!memory) at<P>(self, 0x3a8) = views::allocate(width * height + 0x1bbe);
    if (!canvas || !at<P>(self, 0x98) || !at<P>(self, 0x3a8)) {
        release(self);
        return self;
    }
    selectWriters(self, canvas);
    at<unsigned>(self, 0x3c8) = at<unsigned>(self, 0x3cc) = step;
    at<unsigned>(self, 0x3c0) = (width << 16) / step;
    at<unsigned>(self, 0x3c4) = (height << 16) / step;
    at<int>(self, 0x90) = x;
    at<int>(self, 0x94) = y;
    bool flc = at<unsigned short>(self, 8) == 0xaf12;
    int first = flc ? at<int>(self, 0x54) : 128;
    if (memory) at<int>(self, 0x3b0) = first;
    else {
        if (member) first += at<int>(self, 0x3b4);
        if (flc) invoke(gameEntry::seekStream, files, file, first, 0);
        if (member) at<int>(self, 0x3b8) = invoke<int>(0x49f694, files, file);
    }
    at<int>(self, 0x88) = 0;
    at<int>(self, 0x3ec) = 1;
    NextFlicPalette(self, nullptr);
    at<gameAbi::Method<void, int>>(at<P>(self, 0), 12)(self, 0);
    return self;
}
}

extern "C" P __fastcall OpenFlicFile(P self, void *, const char *name, P canvas, int x, int y, unsigned zoom)
{
    return flicFrames::open(self, name, nullptr, nullptr, canvas, x, y, zoom);
}

extern "C" P __fastcall OpenFlicMember(P self, void *, ArchiveRecord *file, P canvas, int x, int y, unsigned zoom)
{
    return flicFrames::open(self, nullptr, file, nullptr, canvas, x, y, zoom);
}

extern "C" P __fastcall OpenFlicMemory(P self, void *, P canvas, P memory, int x, int y, unsigned zoom)
{
    return flicFrames::open(self, nullptr, nullptr, memory, canvas, x, y, zoom);
}

extern "C" void __fastcall CloseFlic(P self, void *)
{
    at<P>(self, 0) = game<P>(0x52d928);
    if (at<int>(self, 0x3ec)) flicFrames::release(self);
}
