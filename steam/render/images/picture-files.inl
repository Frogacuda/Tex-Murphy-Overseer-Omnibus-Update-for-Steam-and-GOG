namespace pictureFiles {
struct Picture {
    int width, height, depth, first, colors;
    P palette, source, canvas;
    int ownsSource, ownsCanvas, flip, format;
};
static_assert(sizeof(Picture) == 48);
enum { Tga = 1, Gif, Jpeg };
Picture &picture(P self) { return *reinterpret_cast<Picture *>(self); }
void release(P buffer) { game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(buffer); }
}

extern "C" void __fastcall ReadTgaFile(P self, void *, char *path, char *member)
{
    auto &p = pictureFiles::picture(self);
    P data = nullptr;
    int length = readPicture(path, member, true, data);
    if (!data) return;
    if (length < 18 || length < 18 + int(data[0])) {
        pictureFiles::release(data);
        return;
    }
    p.source = data;
    p.ownsSource = 1;
    p.flip = !(data[17] & 0x20);
}

namespace pictureFiles {
static P allocateCanvas(int depth, P palette, int width, int height, P pixels)
{
    unsigned ctor;
    switch (depth) {
    case 8: ctor = 0x4b76f4; break;
    case 16: ctor = palette ? 0x4ba3c4 : 0x4bb36c; break;
    case 24: ctor = 0x4b979c; break;
    case 32: ctor = 0x4b8b2c; break;
    default: return nullptr;
    }
    P storage = views::allocate(0xf8);
    return storage ? views::invoke<P>(ctor,storage,width,height,pixels) : nullptr;
}

static P takeJpegCanvas(JpegReader &reader)
{
    if (!reader.workspace || reader.componentCount == 2) return nullptr;
    // JPEG rows are padded to complete blocks. Only the original dimensions
    // should be visible through the clip rectangle.
    int width = reader.across * reader.horizontal * 8;
    int height = reader.down * reader.vertical * 8;
    P canvas = allocateCanvas(reader.componentCount*8, nullptr, width, height,
                              static_cast<P>(reader.workspace));
    if (!canvas) return nullptr;
    reader.workspace = nullptr;
    canvas[0x40] &= ~1;
    raster::Region visible{0,0,reader.width-1,reader.height-1};
    at<raster::Region>(canvas,0x20) = intersectInclusive(visible,at<raster::Region>(canvas,0x30));
    return canvas;
}

P openPicture(P self, char *path, char *member, int format)
{
    auto &p = picture(self);
    p.source = p.canvas = nullptr;
    p.ownsSource = p.ownsCanvas = p.flip = 0;
    if (!format) {
        unsigned extension = game<unsigned(__cdecl *)(char *)>(0x4da990)(member ? member : path);
        format = extension == 0x4649472e ? Gif : extension == 0x47504a2e ? Jpeg : Tga;
    }
    p.format = format;
    switch (format) {
    case Tga: ReadTgaFile(self, nullptr, path, member); break;
    case Gif: LoadGifImage(self, nullptr, path, member); break;
    case Jpeg: {
        JpegReader reader{};
        LoadJpegImage(&reader, nullptr, member ? member : path, member ? path : nullptr);
        P decoder = reinterpret_cast<P>(&reader);
        if (!reader.error) {
            p.canvas = takeJpegCanvas(reader);
            p.ownsCanvas = p.canvas != nullptr;
        }
        views::invoke(0x4ee874, decoder);
        break;
    }
    }
    return self;
}
}

extern "C" P __fastcall InitFilePicture(P self, void *, char *path, int format)
{
    return pictureFiles::openPicture(self, path, nullptr, format);
}

extern "C" P __fastcall InitArchivePicture(P self, void *, char *archive, char *name, int format)
{
    return pictureFiles::openPicture(self, archive, name, format);
}

extern "C" P __fastcall CreatePictureCanvas(P self, void *, int display, P pixels)
{
    using namespace pictureFiles;
    auto &p = picture(self);
    p.canvas = allocateCanvas(p.depth,p.palette,p.width,p.height,pixels);
    if (p.canvas && (p.depth == 8 || (p.depth == 16 && p.palette))) {
        at<int>(p.canvas, 0x70) = display;
        at<int>(p.canvas, 0xc4) = 0;
        if (p.depth == 8 && p.format == Tga && p.palette) {
            for (int i = 0; i < p.colors; ++i)
                std::swap(p.palette[3*i], p.palette[3*i+2]);
        }
        views::dispatch(p.canvas, 0x48, p.palette, p.first, p.colors);
    }
    return p.canvas;
}

namespace pictureFiles {
// Mode 2 gives the canvas a private pixel block. Mode 1 ties the
// lifetime of the canvas to the enclosing picture.
void build(P self, int mode, int display, P pixels, unsigned size)
{
    if (!size || !pixels) return;
    auto &p = picture(self);
    if (mode == 2) {
        P copy = views::allocate(size);
        if (!copy) return;
        std::memcpy(copy, pixels, size);
        pixels = copy;
    }
    p.canvas = CreatePictureCanvas(self, nullptr, display, pixels);
    if (mode == 2) {
        if (p.canvas) at<unsigned>(p.canvas, 0x40) &= ~1u;
        else release(pixels);
    }
    if (mode == 1) p.ownsCanvas = 1;
}
}

extern "C" void __fastcall BuildGifCanvas(P self, void *, int mode, int display)
{
    auto &p = pictureFiles::picture(self);
    if (p.source && !p.canvas)
        pictureFiles::build(self, mode, display, p.source, unsigned(p.width) * p.height);
}

extern "C" void __fastcall BuildTgaCanvas(P self, void *, int mode, int display)
{
    auto &p = pictureFiles::picture(self);
    P header = p.source;
    if (!header || p.canvas) return;
    p.width = at<unsigned short>(header, 12);
    p.height = at<unsigned short>(header, 14);
    p.depth = header[16];
    p.first = at<unsigned short>(header, 3);
    p.colors = at<unsigned short>(header, 5);
    P data = header + 18 + header[0];
    p.palette = header[1] ? data : nullptr;
    // The original skipped decoding these packet formats entirely.
    if (header[2] == 128 || (header[2] & 8)) return;
    if (header[2] == 1) data += (header[7] * p.colors + 7) / 8;
    auto size = static_cast<unsigned long long>(p.width) * p.height * ((p.depth + 7) / 8);
    if (size <= INT_MAX) pictureFiles::build(self, mode, display, data, unsigned(size));
}

extern "C" void __fastcall SaveTgaFile(P self, void *, char *name)
{
    using views::invoke;
    P canvas = pictureFiles::picture(self).canvas;
    if (!canvas) return;
    int width = raster::state(canvas).width, height = raster::state(canvas).height, depth = raster::state(canvas).bits;
    int bytes = (depth + 1) / 8;
    if (width <= 0 || height <= 0 || width > 65535 || height > 65535) return;
    P scratch = depth == 16 ? views::allocate(width * 2) : nullptr;
    if (depth == 16 && !scratch) return;
    P files = gameAbi::slot(gameSlot::packReader);
    if (P file = invoke<P>(gameEntry::openGameArchive, files, name, 0x21)) {
        unsigned char header[18]{0, 0, 2};
        at<unsigned short>(header, 12) = static_cast<unsigned short>(width);
        at<unsigned short>(header, 14) = static_cast<unsigned short>(height);
        header[16] = static_cast<unsigned char>(bytes * 8);
        invoke(0x49f2c9, files, file, header, 18);
        for (int y = height - 1; y >= 0; --y) {
            P row{};
            views::dispatch<P *>(canvas, 4, &row, 0, y);
            if (!row) break;
            if (scratch) {
                // Convert RGB565 to the 15-bit TGA layout without changing the screen.
                for (int x = 0; x < width; ++x) {
                    unsigned pixel = at<unsigned short>(row, 2*x);
                    at<unsigned short>(scratch, 2*x) = static_cast<unsigned short>(((pixel >> 1) & 0x7fe0) | (pixel & 31));
                }
            }
            invoke(0x49f2c9, files, file, scratch ? scratch : row, width * bytes);
        }
        invoke(gameEntry::closeStream, files, file);
    }
    if (scratch) pictureFiles::release(scratch);
}
