namespace canvasStorage
{
enum Borrowed : unsigned { pixels = 1, rows = 2, palette = 4, lock = 8 };

static void initialize(P self, int width, int height, int depth, int stride)
{
    auto &surface = raster::state(self);
    surface.methods = game<P>(0x52e1d0);
    surface.lock = nullptr;
    surface.backing = nullptr;
    surface.width = width;
    surface.height = height;
    surface.bits = depth;
    surface.stride = stride;
    surface.originX = surface.originY = 0;
    at<RECT>(self, 0x20) = {0, 0, width - 1, height - 1};
    at<RECT>(self, 0x30) = {(std::min)(0, width - 1), (std::min)(0, height - 1),
                            (std::max)(0, width - 1), (std::max)(0, height - 1)};
    surface.swapChannels = *game<P>(0x585180);
    surface.padFirst = *game<P>(0x56b848);
    surface.borrowed &= ~15u;
    for (int offset : {0x4c, 0x50, 0x58, 0x60, 0x64, 0x68, 0x6c, 0x74, 0x80, 0x84,
                       0x94, 0x98, 0xa8, 0xb4, 0x78, 0xcc, 0xd4, 0xd8, 0xdc, 0xe4, 0xe8, 0xf0, 0xf4})
        at<int>(self, offset) = 0;
    surface.linePattern = 0xffff;
    surface.flags = 0;
    at<int>(self, 0x90) = at<int>(self, 0xbc) = at<int>(self, 0xc0) = -1;
    for (int offset : {0xa4, 0xac, 0xb0, 0xb8}) at<int>(self, offset) = 1 << 16;
    surface.step = 1;
    game<void(__cdecl *)()>(0x4a1540)();
    views::invoke(0x4a15d6, self);
}

static void buildRows(P self, int capacity, int step)
{
    int *offsets = reinterpret_cast<int *>(views::allocate(capacity * sizeof(int)));
    raster::state(self).rows = offsets;
    if (offsets)
        for (int y = 0; y < raster::state(self).height; ++y) offsets[y] = step * y;
}

static P buffer(P self, int width, int height, int depth, P data, bool owned)
{
    // A monochrome canvas addresses individual bits even though the
    // allocation rounds each row up to a whole number of bytes.
    int stride = ((depth + 1) >> 3) * width;
    int step = depth == 1 ? width : stride;
    initialize(self, width, height, depth, owned ? step : stride);
    if (owned) {
        int bytes = depth == 1 ? (width + 7) / 8 : stride;
        data = views::allocate(unsigned(bytes) * height);
    } else raster::state(self).borrowed |= pixels;
    raster::state(self).pixels = data;
    buildRows(self, (std::max)(width, height), step);
    return self;
}
}

extern "C" P __fastcall CreateOwnedCanvas(P self, void *, int w, int h, int bits)
{
    return canvasStorage::buffer(self, w, h, bits, nullptr, true);
}

extern "C" P __fastcall CreateBufferCanvas(P self, void *, int w, int h, int bits, P data)
{
    return canvasStorage::buffer(self, w, h, bits, data, false);
}

extern "C" P __fastcall CreateRowCanvas(P self, void *, int w, int h, int bits, P rows, P data)
{
    canvasStorage::initialize(self, w, h, bits, ((bits + 7) >> 3) * w);
    raster::state(self).pixels = data;
    at<P>(self, 0x48) = rows;
    at<int>(self, 0x8c) = 0;
    raster::state(self).borrowed |= canvasStorage::pixels | canvasStorage::rows;
    return self;
}

extern "C" P __fastcall WrapDisplayCanvas(P self, void *, Pixels *surface)
{
    // The compositor owns both display buffers. Their layout is always
    // 32-bit, independent of the pixel formats used for inventory art.
    if (!display || !surface) return nullptr;
    int stride = int(display->w * sizeof(Pixel));
    canvasStorage::initialize(self, display->w, display->h, 32, stride);
    at<Pixels *>(self, 0x7c) = surface;
    at<Pixel *>(self, 0x44) = surface->data();
    raster::state(self).borrowed |= canvasStorage::pixels;
    P shared = raster::state(self).lock = views::allocate(8);
    if (shared) memset(shared, 0, 8);
    game<void(__cdecl *)(P)>(0x4ad602)(self + 0x44);
    game<void(__cdecl *)(P)>(0x4ad76f)(self + 0x7c);
    canvasStorage::buildRows(self, display->h, stride);

    for (int i = 0; i < 256; ++i) {
        int value = (std::min)(255, 192 + 2 * i / 7);
        game<int *>(0x5874c8)[i] = (value & ~1) << 7;
    }
    P scale = game<P>(0x57d168);
    for (int gain = 0; gain < 128; ++gain)
        for (int value = 0; value < 256; ++value)
            *scale++ = static_cast<unsigned char>((value * gain) >> 7);
    return self;
}

extern "C" void __fastcall DestroyPixelCanvas(P self, void *)
{
    using namespace canvasStorage;
    raster::state(self).methods = game<P>(0x52e1d0);
    if (at<P>(self, 0x7c)) {
        game<void(__cdecl *)(P)>(0x4ad69b)(self + 0x44);
        game<void(__cdecl *)(P)>(0x4ad808)(self + 0x7c);
    }
    views::invoke(0x4a1630, self);
    auto release = [self](int offset, unsigned mask) {
        P data = at<P>(self, offset);
        if (data && !(raster::state(self).borrowed & mask)) puzzle::Bank{}.free(data);
    };
    release(0x44, pixels);
    release(0x48, rows);
    release(0x94, palette);
    release(4, canvasStorage::lock);
}
