namespace panelSetup
{
using raster::Region;
using views::dispatch;
using views::invoke;
extern "C" P __fastcall ConfigIconSetup(P s, void *, int id, P canvas)
{
    invoke(gameEntry::initGameDialog, s, 0x417, 0, 0);
    at<P>(s, 0x0) = game<P>(0x52a4d8);
    at<int>(s, 0x101) = id;
    at<int>(s, 0xc) = 0;
    puzzle::keyArtwork(canvas);
    memset(s + 0x105, 0, 20);
    for (int n = 0; n < 4; ++n)
    {
        char name[80];
        sprintf_s(name, game<const char *>(0x5394fc), n + 1);
        alignas(4) unsigned char art[48]{};
        invoke(gameEntry::initArchivePicture, art, game<P>(0x53950c), name, 0);
        at<P>(s, 0x109 + n * 4) = invoke<P>(gameEntry::tgaCanvas, art, 2, at<int>(itemResources::screen(), 16));
        invoke(gameEntry::destroyTga, art);
    }
    invoke(gameEntry::customizeDialog, s, canvas, 0, *game<P *>(0x53e860), 8, 16, 0, 0, 640, 480);
    return s;
}

extern "C" void __fastcall PaintWrappedPanel(P s, void *)
{
    P canvas = at<P>(s, 0x101);
    game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(canvas);
    actionIcons::rgb(canvas, 255, 0, 0);
    using Wrap = char *(__cdecl *)(char *, int, int, char *, int *, P, int);
    auto text = reinterpret_cast<char *>(
        invoke<P>(gameEntry::lookupGameString, gameAbi::slot(gameSlot::resources), 12000 + at<int>(s, 0x111 + 4 * at<int>(s, 0x1dd))));
    int y = 75;
    do
    {
        char line[156];
        int width;
        text = game<Wrap>(gameEntry::wrapMovieCaption)(text, 330, 0, line, &width, at<P>(s, 0x109), 1);
        controlPaint::position(canvas, 187, y);
        actionIcons::rgb(canvas, 255, 0, 0);
        invoke(gameEntry::drawText, canvas, line, 0);
        y += 16;
    } while (*text);
    controlPaint::Paint paint(nullptr);
    CopyCanvasRegion(paint.canvas, nullptr, at<int>(s, 0x14) + 185, at<int>(s, 0x18) + 73, canvas,
                     Region{185, 73, 521, 109});
}

extern "C" P __fastcall SlotPanelSetup(P s, void *)
{
    puzzle::initPattern(s, 7, 0x52a698);
    for (int offset : {0x4f7, 0x50b, 0x580, 0x5a0, 0xb60})
        memset(s + offset, 0, 16);
    memset(s + 0x574, 0, 8);
    memset(s + 0x590, 0, 8);
    for (int n = 0; n < 15; ++n)
        invoke(0x4140a0, s + 0x5b8 + 96 * n);
    at<int>(s, 0xb70) = 0;
    at<P>(s, 0xb5c) = invoke<P>(gameEntry::extractCanvasRegion, at<P>(s, 0x101), 221, 178, 229, 186);
    at<int>(s, 0x51b) = 0;
    at<P>(s, 0x57c) = invoke<P>(gameEntry::extractCanvasRegion, at<P>(s, 0x101), 0, 0, 48, 48);
    at<int>(s, 0x4db) = -1;
    memset(s + 0x4df, 0, 12);
    invoke(0x412be1, s);
    at<int>(s, 0xb74) = at<int>(s, 0xb78) = at<int>(s, 0x523) = 0;
    at<int>(s, 0x570) = 8;
    at<P>(s, 0x51f) = helpEvents::allocate(16000);
    at<int>(s, 0x527) = -1;
    at<int>(s, 0x4ec) = 145;
    at<unsigned char>(s, 0x533) = 0;
    memset(s + 0x5b8, 0, 15 * 96);
    at<int>(s, 0x5b4) = 0;
    at<int>(s, 0x564) = 3;
    at<int>(s, 0x56c) = *game<P>(0x567691) ? 1140 : 1710;
    invoke(0x4114a6, s);
    P canvas = at<P>(s, 0x101);
    at<P>(canvas, 0x64) = at<P>(s, 0x196);
    actionIcons::rgb(canvas, 255, 255, 0);
    controlPaint::enableTransparency(canvas);
    char label[32];
    invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), 73, label, 30);
    invoke(gameEntry::copyBitmapText, canvas, 54 - invoke<int>(gameEntry::bitmapTextWidth, at<P>(s, 0x196), label) / 2, 462, label);
    return s;
}

extern "C" void __fastcall RotateWheels(P s, void *)
{
    invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
    for (int n = 0; n < at<int>(s, 0x647); ++n)
    {
        int delta = at<int>(s, 0x643);
        for (int j = 0; j < 3; ++j)
        {
            P wheel = s + 0x4db + j * 88;
            int &frame = at<int>(wheel, 0x1c);
            frame += delta;
            if (frame >= at<int>(wheel, 0x20))
                frame = 0;
            else if (frame < 0)
                frame = at<int>(wheel, 0x20) - 1;
            delta = -delta;
        }
        for (int offset : {0x4db, 0x58b, 0x533})
            invoke(0x41a528, s, at<P>(s, 0x101), s + offset);
        invoke(gameEntry::playPatternCue, s, 0, 0);
        {
            controlPaint::Paint paint(nullptr);
            Region area = at<Region>(s, 0x64b);
            CopyCanvasRegion(paint.canvas, nullptr, at<int>(s, 0x14) + area.left, at<int>(s, 0x18) + area.top,
                             at<P>(s, 0x101), area);
        }
        game<void(__cdecl *)(int, int)>(gameEntry::waitPuzzleInput)(40, 2);
    }
    invoke(gameEntry::showGamePointer, puzzle::cursor());
    if (!at<int>(s, 0x4f7) && !at<int>(s, 0x54f) && !at<int>(s, 0x5a7))
    {
        *game<P>(0x5677f7) = 1;
        invoke(gameEntry::endDialog, s, 0);
    }
}

extern "C" void __fastcall ClickWheelLever(P s, void *, P msg)
{
    if (!(at<int>(msg, 0x28) & 4))
        return;
    if (at<int>(s, 0x65b))
    {
        at<int>(msg, 0x28) = 2;
        return;
    }
    int x, y;
    invoke(gameEntry::readCursorPosition, puzzle::cursor(), &x, &y);
    bool upper = y - at<int>(s, 0x18) <= 105;
    int index = at<int>(msg, 0x1c) - 2200;
    if (unsigned(index) >= 3) return;
    at<int>(s, 0x643) = (upper ? 1 : -1) * (index == 1 ? -1 : 1);
    at<int>(s, 0x65b) = 1;
    invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
    P tile = s + 0x5e3 + 32 * index, screen = itemResources::screen();
    for (int frame : {1, 2, 3, 2, 1, 0})
    {
        at<int>(tile, 0xc) = frame && upper ? frame + 3 : frame;
        invoke(0x41aacf, s, screen, tile);
        game<void(__cdecl *)(int, int)>(gameEntry::waitPuzzleInput)(160, 2);
    }
    at<int>(msg, 0x28) = 2;
    invoke(gameEntry::showGamePointer, puzzle::cursor());
    at<int>(s, 0x647) = at<int>(s, 0x4fb + 88 * index);
    RotateWheels(s, nullptr);
    at<int>(s, 0x65b) = 0;
}
} // namespace panelSetup
