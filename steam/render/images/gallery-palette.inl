namespace galleryPalette
{
using raster::Region;
using views::dispatch;
using views::invoke;
extern "C" P __fastcall InitializeConfigGallery(P s, void *, int id, P canvas)
{
    invoke(gameEntry::initGameDialog, s, 1022, 0, 0);
    at<P>(s, 0x0) = game<P>(0x52de28);
    at<int>(s, 0x10d) = id;
    at<P>(s, 0x109) = *game<P *>(0x53e860);
    at<int>(s, 0x149) = at<int>(s, 0x14d) = at<int>(s, 0x159) = at<int>(s, 0x155) = at<int>(s, 0x15d) = 0;
    memset(s + 0x111, 0, 56);
    at<int>(s, 0xc) = 0;
    at<P>(s, 0x101) = canvas;
    puzzle::keyArtwork(canvas);
    for (int j = 0; j < 14; ++j)
    {
        char name[80];
        sprintf_s(name, game<const char *>(0x540e84), j);
        alignas(4) BYTE art[48]{};
        invoke(gameEntry::initArchivePicture, art, game<P>(0x540e94), name, 0);
        at<P>(s, 0x111 + 4 * j) = invoke<P>(gameEntry::tgaCanvas, art, 2, raster::state(itemResources::screen()).bits);
        invoke(gameEntry::destroyTga, art);
    }
    invoke(gameEntry::customizeDialog, s, canvas, 0, at<P>(s, 0x109), 8, 16, 0, 0, 640, 480);
    return s;
}

extern "C" void __fastcall DefaultIndexedPalette(P s, void *)
{
    at<int>(s, 0x70) = 18;
    P &table = at<P>(s, 0x94);
    if (!table)
    {
        table = helpEvents::allocate(1024);
        if (!table)
            return;
        memset(table, 0, 1024);
        at<int>(s, 0x40) &= ~4;
    }
    auto set = [&](int n, int r, int g, int b) {
        P entry = table + 4 * n;
        entry[0] = BYTE(r);
        entry[1] = BYTE(g);
        entry[2] = BYTE(b);
    };
    for (int j = 0; j < 32; ++j)
        set(j, j * 2, j * 2, j * 2);
    // The original green ramp uses the full quotient, including byte wrap.
    for (int j = 0; j < 216; ++j)
        set(j + 32, 2 + 12 * (j / 36), 2 + 12 * (j / 6), 2 + 12 * (j % 6));
    set(248, 1, 1, 1);
    set(249, 63, 0, 0);
    set(250, 0, 63, 0);
    set(251, 0, 0, 63);
    set(252, 0, 63, 63);
    set(253, 63, 0, 63);
    set(254, 63, 63, 0);
    set(255, 63, 63, 63);
}

extern "C" void __fastcall LoadDevicePalette(P s, void *, P colors, int first, int count)
{
    if (!colors || !at<P>(s, 0x94) || first < 0 || first >= 256 || count <= 0 || count > 256 - first)
        return;
    BYTE source[768];
    memcpy(source, colors, count * 3);
    P table = at<P>(s, 0x94) + first * 4;
    memset(table, 0, count * 4);
    for (int j = 0; j < count; ++j)
    {
        P rgb = source + j * 3;
        if (at<int>(s, 0xc4))
            std::swap(rgb[0], rgb[2]);
        unsigned r = rgb[0], g = rgb[1], b = rgb[2];
        unsigned &pixel = at<unsigned>(table, j * 4);
        switch (at<int>(s, 0x70))
        {
        case 15:
            pixel = ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
            break;
        case 16:
            pixel = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
            break;
        case 18:
            pixel = r | (g << 8) | (b << 16);
            break;
        case 24:
            pixel = (r << 16) | (g << 8) | b;
            break;
        case 32:
            pixel = ((r << 16) | (g << 8) | b) << (at<int>(s, 0xc8) ? 8 : 0);
            break;
        }
    }
    if (at<int>(s, 0x70) == 18)
        dispatch(s, 0x44, table, first, count);
}

extern "C" void __fastcall BuildImagePalette(P s, void *, P colors, int first, int count)
{
    if (first < 0 || first > 256 || count < 0 || count > 256 - first || (!colors && count))
        return;
    P &table = at<P>(s, 0x94);
    if (table && !(at<int>(s, 0x40) & 4))
        helpEvents::release(table);
    table = helpEvents::allocate(4 * (first + count));
    at<int>(s, 0x40) &= ~4;
    if (!table)
        return;
    memset(table, 0, 4 * (first + count));
    if (at<int>(s, 0xc4))
        for (int j = 0; j < count; ++j)
            std::swap(colors[3 * j], colors[3 * j + 2]);
    for (int j = 0; j < count; ++j)
    {
        unsigned value = 0;
        // Packed inputs have a three-byte stride. Never read beyond the last triple.
        memcpy(&value, colors + 3 * j, j + 1 < count ? 4 : 3);
        int format = at<int>(s, 0x70);
        if (format == 15 || format == 16)
            value = game<unsigned(__cdecl *)(unsigned)>(format == 15 ? 0x4bb240 : 0x4bb270)(value);
        else if (format != 18)
            value = (value & 0xffffff) << (at<int>(s, 0xc8) ? 8 : 0);
        at<unsigned>(table, 4 * (first + j)) = value;
    }
}
} // namespace galleryPalette
