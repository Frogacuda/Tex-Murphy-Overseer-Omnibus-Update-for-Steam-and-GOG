namespace actionIcons
{
static Pixel rgb(P canvas, int r, int g, int b)
{
    using Pack = Pixel *(__thiscall *)(P, Pixel *, int, int, int);
    Pixel result{};
    return *at<Pack>(raster::state(canvas).methods, 0x28)(canvas, &result, r, g, b);
}

static void keyed(P canvas)
{
    raster::state(canvas).key = rgb(canvas, 255, 0, 255);
    canvas[0x5e] |= 8;
    SelectCanvasRaster(canvas, nullptr, canvas[0x5e] >> 4, -1);
}
}

extern "C" void __fastcall CaptureTgaScreen(P self, void *)
{
    if (game<int(__cdecl *)()>(0x51b8d0)() < 3) return;
    char filename[32];
    P files = gameAbi::slot(gameSlot::packReader);
    for (unsigned i = 0; ; ++i) {
        std::snprintf(filename, sizeof(filename), "SCRN%04u.TGA", i);
        auto file = OpenGameArchive(files, nullptr, filename, 0);
        if (!file) break;
        CloseArchive(files, nullptr, file);
    }
    alignas(4) unsigned char image[48]{};
    views::invoke(0x4db03a, image, at<P>(self, 0x1c));
    views::invoke(gameEntry::beginWindowPaint, self, P{});
    views::invoke(0x4dbbfb, image, filename);
    views::invoke(gameEntry::finishWindowPaint, self);
    views::invoke(gameEntry::destroyTga, image);
}

extern "C" void __fastcall ClearPanelOverlay(P self, void *)
{
    int &index = at<int>(self, 0x1c9);
    if (index < 0) return;
    P canvas = views::invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), P{});
    actionIcons::keyed(canvas);
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    auto sprite = [&] { return at<P>(self, 0x139 + index * 4); };
    views::invoke(0x473a72, sprite());
    views::invoke(0x4739cc, sprite());
    views::invoke(0x4735e5, sprite(), 0);
    views::invoke(gameEntry::finishWindowPaint, puzzle::manager());
    index = -1;
    at<int>(self, 0x1cd) = 0;
}

extern "C" void __fastcall RestoreCanvasArea(P self, void *)
{
    P &saved = at<P>(self, 0x38);
    if (!saved || !at<int>(self, 0x34)) return;
    P canvas = views::invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), at<P>(puzzle::manager(), 4));
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    canvas[0x5e] &= 0xf7;
    SelectCanvasRaster(canvas, nullptr, canvas[0x5e] >> 4, -1);
    BlitCanvas(canvas, nullptr, at<int>(self, 0x3c), at<int>(self, 0x40), saved);
    views::invoke(gameEntry::finishWindowPaint, puzzle::manager());
    puzzle::dispose(saved);
    saved = nullptr;
}
