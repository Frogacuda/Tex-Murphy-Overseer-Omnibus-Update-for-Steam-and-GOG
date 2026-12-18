// GIF and JPEG callers use opposite argument orders for archive members.
// Both also support loose files and the currently selected room archive.
static int readPicture(char *path, char *member, bool gifFile, P &data)
{
    using Open = P(__thiscall *)(P, char *, int);
    using Close = void(__thiscall *)(P, P);
    using Read = int(__thiscall *)(P, P, P, int);
    using Extract = int(__thiscall *)(P, P, char *, P *);
    auto allocate = game<P(__cdecl *)(unsigned)>(0x424b65);
    auto manager = *game<P *>(0x53e838);
    auto file = game<Open>(0x49eacb)(manager, path, 0);
    data = nullptr;
    int length = 0;
    if (!member && (gifFile || !file)) game<char *(__cdecl *)(char *)>(0x5275e0)(path);
    if (file)
    {
        if (member) length = game<Extract>(0x49f8cf)(manager, file, member, &data);
        else
        {
            using Measure = int(__thiscall *)(P, P);
            int size = gifFile ? at<int>(file, 0x15a) : game<Measure>(0x49f6d4)(manager, file);
            if (size > 0 && (data = allocate(size))) length = game<Read>(0x49f269)(manager, file, data, size);
        }
        game<Close>(0x49ef6d)(manager, file);
    }
    else if (!member)
    {
        if (auto archive = *game<P *>(0x564f18))
            length = game<Extract>(0x49f8cf)(manager, archive, path, &data);
    }
    return length;
}

// The caller owns the returned pixel buffer and borrows the palette.
extern "C" void __fastcall LoadGifImage(P target, void *, char *path, char *member)
try
{
    auto allocate = game<P(__cdecl *)(unsigned)>(0x424b65);
    auto release = game<void(__cdecl *)(P)>(0x424b8a);
    P data;
    int length = readPicture(path, member, true, data);
    if (!data) return;
    std::unique_ptr<unsigned char, decltype(release)> source(data, release);
    auto &state = *game<GifDecoder *>(0x595170);
    auto &image = *game<gif_image::Image *>(0x55ecc8);
    using F = gif_image::Functions;
    F fn{game<decltype(F::palette)>(0x4f0f66), game<decltype(F::extension)>(0x4f0fce),
         game<decltype(F::begin)>(0x4f0bf9), game<decltype(F::row)>(0x4f1354)};
    if (length <= 0 || !gif_image::header(state, image, data, length, fn)) return;

    state.prefix = reinterpret_cast<unsigned short *>(allocate(8192));
    state.suffix = allocate(4096);
    state.base = allocate(4096);
    state.pixels = nullptr;
    auto pixels = allocate(image.width * image.height);
    if (pixels && state.prefix && state.suffix && state.base)
    {
        gif_image::rows(state, pixels, fn);
        *game<gif_image::Image **>(0x594068) = &image;
        at<int>(target, 0) = image.width;
        at<int>(target, 4) = image.height;
        at<int>(target, 8) = 8;
        at<int>(target, 12) = 0;
        at<int>(target, 16) = image.colors;
        at<P>(target, 20) = image.palette;
        at<P>(target, 24) = pixels;
        at<int>(target, 32) = 1;
    }
    else if (pixels) release(pixels);
    // No intermediate pass buffer is allocated, even for interlaced images.
    state.reserved = 0;
    game<void(__cdecl *)()>(0x4f12cc)();
}
OV_FAILURE_VOID
