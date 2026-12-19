static unsigned char nextMarker(JpegReader *image)
{
    return jpeg_scan::marker(*image, [&](jpeg_scan::Segment segment) {
        if (segment == jpeg_scan::Segment::quantization)
        {
            jpeg_scan::quantize(*image, game<const int *>(0x52eed0), game<const double *>(0x52efd0));
            return;
        }
        using Parse = void(__thiscall *)(JpegReader *);
        static constexpr unsigned handlers[] = {0x4ee8e0, 0x4eebc7, 0x4eea2d, 0, 0x4eef78, 0x4ef04c};
        game<Parse>(handlers[unsigned(segment)])(image);
    });
}

static void decodeBlocks(JpegReader *image)
{
    using Decode = int(__thiscall *)(JpegReader *, HuffTable *);
    using Read = int(__thiscall *)(JpegReader *, int);
    jpeg_scan::decode(*image,
        [&](HuffTable *table) { return game<Decode>(0x4ef3df)(image, table); },
        [&](int count) { return game<Read>(0x4ef1f8)(image, count); },
        game<const int *>(0x52eed0));
}

extern "C" JpegReader *__fastcall LoadJpegImage(JpegReader *image, void *, char *name, char *archive)
try
{
    *image = {};
    auto allocate = game<P(__cdecl *)(unsigned)>(0x424b65);
    auto release = game<void(__cdecl *)(P)>(gameEntry::freeGameObject);
    P data;
    int length = readPicture(archive ? archive : name, archive ? name : nullptr, false, data);
    std::unique_ptr<unsigned char, decltype(release)> source(data, release);
    if (!data || length < 20) { image->error = 13; return image; }
    if (std::memcmp(data+6, "JFIF", 4)) { image->error = 1; return image; }
    std::memcpy(image->gap, data, sizeof(image->gap));
    image->cursor = data+20;
    image->untilRestart = 0x100000;
    while (!image->error)
    {
        if (image->cursor > data+length-4) { image->error = 11; break; }
        unsigned size = image->cursor[2]*256u + image->cursor[3];
        if (size < 2 || size+2 > unsigned(data+length-image->cursor)) { image->error = 11; break; }
        if (nextMarker(image) == 0xda) break;
    }
    if (image->error) return image;
    if (!image->haveFrame || !jpeg_scan::layout(*image)) { image->error = 2; return image; }

    using Memory = std::unique_ptr<unsigned char, decltype(release)>;
    Memory coefficients(allocate(image->blocks * 128), release);
    if (!coefficients) { image->error = 14; return image; }
    for (auto &table : image->dc)
        if (!jpeg_scan::build(table)) { image->error = 8; return image; }
    for (auto &table : image->ac)
        if (!jpeg_scan::build(table)) { image->error = 8; return image; }
    unsigned width = image->across * image->horizontal * 8;
    unsigned height = image->down * image->vertical * 8;
    unsigned stride = image->componentCount;
    if (width > 0x7fffffff / height / stride) { image->error = 15; return image; }
    Memory pixels(allocate(width * height * stride), release);
    if (!pixels) { image->error = 15; return image; }
    image->buffer = coefficients.get();
    image->workspace = pixels.get();
    for (int y=0; y<image->down && !image->error; ++y)
        for (int x=0; x<image->across; ++x)
        {
            decodeBlocks(image);
            if (image->error) break;
            jpeg_scan::transform(*image);
            if (image->error) break;
            jpeg_scan::place(*image, x * image->horizontal * 8, y * image->vertical * 8);
        }
    image->buffer = nullptr;
    image->workspace = nullptr;
    if (!image->error)
    {
        jpeg_color::convert(pixels.get(), width, height, stride);
        image->workspace = pixels.release();
    }
    return image;
}
catch (...)
{
    image->buffer = image->workspace = nullptr;
    image->error = 15;
    diagnostics::log("JPEG decode failed");
    return image;
}
