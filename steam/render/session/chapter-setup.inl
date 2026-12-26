namespace chapterSetup
{
using raster::Region;
using views::dispatch;
using views::invoke;
extern "C" P __cdecl CreateDisplayCanvas(P surface, int)
{
    // The compositor supplies 32-bit pixel storage for every display mode.
    P canvas = helpEvents::allocate(248);
    return canvas ? invoke<P>(0x4b8c60, canvas, surface) : nullptr;
}

extern "C" void __cdecl InitializeGameTheme()
{
    P screen = itemResources::screen();
    *game<P *>(0x53e860) = invoke<P>(gameEntry::readSmoothFont, gameAbi::slot(gameSlot::resources), game<P>(0x53f2f0), game<P>(0x53f2e4));
    *game<P *>(0x53e864) = invoke<P>(gameEntry::readSmoothFont, gameAbi::slot(gameSlot::resources), game<P>(0x53f308), game<P>(0x53f2fc));
    at<P>(screen, 0x68) = *game<P *>(0x53e860);
    invoke(0x4c6ce6, gameAbi::slot(gameSlot::windows), *game<P *>(0x53e860));
    gameView::windows().captionFont = *game<P *>(0x53e864);
    alignas(4) unsigned char art[48]{};
    invoke(0x4daa7b, art, game<P>(0x53f314), 0);
    P source = invoke<P>(gameEntry::tgaCanvas, art, 1, at<int>(screen, 0x10)), tile = nullptr;
    if (source)
    {
        tile = dispatch<P>(screen, 0x1c, at<int>(source, 0x8), at<int>(source, 0xc));
        if (tile)
            StretchCanvasRegion(tile, nullptr, at<Region>(tile, 0x20), source, at<Region>(source, 0x20));
    }
    invoke(gameEntry::destroyTga, art);
    if (tile)
        invoke(0x4c821c, gameAbi::slot(gameSlot::windows), tile);
    game<void(__cdecl *)(P)>(0x4c1883)(game<P>(0x53edd0));
    constexpr unsigned keys[] = {0x53f334, 0x53f33c, 0x53f348, 0x53f354, 0x53f35c,
                                 0x53f364, 0x53f36c, 0x53f374, 0x53f37c};
    constexpr int defaults[] = {-1, -1, -1, -1, -1, -1, 106, 114, 107};
    for (int n = 0; n < 9; n += 3)
    {
        int rgb[3]{};
        bool valid = true;
        for (int j = 0; j < 3; ++j)
        {
            ReadProfileNumber("COLORS", game<const char *>(keys[n + j]), defaults[n + j], &rgb[j], "TILE.INI");
            if (unsigned(rgb[j]) > 255)
                valid = false;
        }
        if (valid)
            for (int j = 0; j < 3; ++j)
                game<P>(0x594018)[n + 2 - j] = BYTE(n ? rgb[j] : rgb[j] * 100 / 165);
    }
    FlushSettings("TILE.INI");
    *game<int *>(0x55ea98) += 2;
}

extern "C" P __fastcall InitializeIconBag(P s, void *)
{
    at<P>(s, 0x18) = helpEvents::allocate(224);
    at<P>(s, 0x1c) = helpEvents::allocate(36 * 0x1040);
    P canvas = helpEvents::allocate(248);
    invoke(0x4b785c, canvas, 56, 56, at<P>(s, 0x18), at<P>(s, 0x1c));
    at<P>(s, 0x4) = canvas;
    invoke(0x4ab37a, canvas, 56, 56);
    at<P>(s, 0x0) = raster::state(canvas).palette;
    at<P>(s, 0x2f6) = s + 0x16a;
    at<int>(s, 0x8) = 0;
    at<short>(s, 0x31e) = -1;
    memset(s + 0x16a, 0, 36 * 11);
    for (int n = 0; n < 36; ++n)
    {
        P slot = s + 0x16a + 11 * n;
        at<short>(slot, 0x0) = -1;
        at<P>(slot, 0x6) = at<P>(s, 0x1c) + n * 0x1040;
        at<P>(slot, 0x2) = at<P>(slot, 0x6) + 1024;
    }
    bool large = raster::state(itemResources::screen()).height == 600;
    at<int>(s, 0x2fa) = large ? 5 : 4;
    at<int>(s, 0x2fe) = large ? 6 : 5;
    at<int>(s, 0x302) = at<int>(s, 0x2fa) * at<int>(s, 0x2fe);
    auto box = reinterpret_cast<short *>(s + 0x7a);
    for (int col = 0; col < at<int>(s, 0x2fa); ++col)
        for (int row = 0; row < at<int>(s, 0x2fe); ++row)
        {
            short x = short(48 + col * (large ? 70 : 64)),
                  y = short((large ? 160 : 128) + row * (large ? 67 : 64));
            *box++ = x;
            *box++ = y;
            *box++ = short(x + 55);
            *box++ = short(y + 55);
        }
    return s;
}

static void filename(char *name, int n)
{
    name[1] = char('0' + n / 10);
    name[2] = char('0' + n % 10);
}

static void placeChapterCaption(P caption)
{
    bool large = raster::state(itemResources::screen()).height == 600;
    CaptionMove(caption, nullptr, captionCenter(580) - (large ? 35 : 15), large ? 500 : 420, 580, large ? 100 : 80);
    captionMode(caption) = CaptionMode::chapter;
}

extern "C" int __fastcall SelectGameChapter(P s, void *, int id, short *data)
{
    game<void(__cdecl *)()>(0x415149)();
    invoke(0x4f2984, gameAbi::slot(gameSlot::mixer));
    P caption = at<P>(gameAbi::slot(gameSlot::rootView), 0xc4);
    invoke(gameEntry::clearVoiceCaption, caption);
    placeChapterCaption(caption);
    at<int>(s, 0x11c) = id;
    *game<short *>(0x567733) = short(id);
    *game<P>(0x567735) = 1;
    for (int list = 0; list < 2; ++list)
        while (*data++ != -1)
        {
        }
    char name[] = "c00.dat";
    filename(name, *data++);
    if (!invoke<int>(0x41461f, gameAbi::slot(gameSlot::script), game<P>(0x53f95c), name))
        return 0;
    for (int offset : {0x34a, 0x66a})
    {
        for (int j = 0; j < 200; ++j)
        {
            short key = *data++;
            at<short>(gameAbi::slot(gameSlot::script), offset + j * 2) = key;
            if (key == -1)
                break;
            at<short>(gameAbi::slot(gameSlot::script), offset + 400 + j * 2) = *data++;
        }
    }
    invoke(0x4465d1, game<P>(gameSlot::profile), id, s + 0x120);
    return 1;
}

extern "C" int __fastcall LoadGameChapter(P s, void *, int id, int entry, int)
{
    char name[] = "c00.dat";
    filename(name, id);
    if (!invoke<int>(0x46b55c, s, game<P>(0x53f96c), name) || !at<P>(s, 0))
        return 0;
    invoke(gameEntry::closeMovie, gameAbi::slot(gameSlot::movies), 0);
    auto panels = [](int enabled) {
        for (int offset : {0xb4, 0xb8, 0xc0, 0xbc, 0xac})
            at<int>(at<P>(gameAbi::slot(gameSlot::rootView), offset), 12) = enabled;
    };
    panels(0);
    for (int offset : {0xc0, 0xb8, 0xbc})
        invoke(0x407451, at<P>(gameAbi::slot(gameSlot::rootView), offset), 0);
    SelectGameChapter(s, nullptr, id, at<short *>(s, 0));
    invoke(0x4147f1, gameAbi::slot(gameSlot::script), entry, 1);
    *gameAbi::slot(gameSlot::script) = 1;
    *game<short *>(0x567739) = short(entry);
    *game<P>(0x567735) = *game<P>(0x569630) = *game<P>(0x569631) = 1;
    at<BYTE>(gameAbi::slot(gameSlot::script), 0x25) = 0;
    invoke(0x414943, gameAbi::slot(gameSlot::script), 0);
    if (!entry)
        invoke(0x41491e, gameAbi::slot(gameSlot::script), 100);
    panels(1);
    return 1;
}
} // namespace chapterSetup
