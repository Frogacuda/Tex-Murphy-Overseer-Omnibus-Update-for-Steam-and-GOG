namespace puzzleArtwork {
using views::invoke;
using views::dispatch;
using raster::Region;

// The same drawing callbacks build cached artwork and update the visible
// board. Only the latter owns a window paint transaction.
template<class Draw>
static void paintTarget(P canvas, Draw draw)
{
    if (canvas != itemResources::screen()) return draw();
    controlPaint::Paint paint(nullptr);
    draw();
}

extern "C" void __fastcall DrawWordBlanks(P self, void *, P canvas)
{
    canvas[0x5e] &= ~8;
    SelectCanvasRaster(canvas, nullptr, canvas[0x5e] >> 4, -1);
    actionIcons::rgb(canvas, 24, 82, 82);
    at<int>(canvas, 0x58) = 0;
    int x = 52;
    for (int i = 0; i < at<int>(self, 0x128c); ++i) {
        controlPaint::position(canvas, x, 226);
        CanvasLineTo(canvas, nullptr, x+16, 226);
        x += at<int>(self, 0x1288);
    }
    controlPaint::enableTransparency(canvas);
}

extern "C" void __fastcall PaintWheelTiles(P self, void *, P canvas, P wheel, P positions)
{
    paintTarget(canvas, [&] {
        int frame = at<int>(wheel, 0x1c);
        for (int step : {4, 4, 5, 4, 4, 4, 5, 4}) {
            int left = (frame % 6)*40, top = (frame / 6)*40;
            CopyCanvasRegion(canvas, nullptr, at<int>(wheel, 4)+positions[frame*2],
                at<int>(wheel, 8)+positions[frame*2+1], at<P>(self, 0x181),
                {left, top, left+39, top+39});
            frame = (frame + step) % 34;
        }
    });
}

extern "C" void __fastcall PaintTileFrame(P self, void *, P canvas, P tile)
{
    paintTarget(canvas, [&] {
        Region source = at<Region>(tile, 0x10);
        int shift = (abs(source.right-source.left)+1)*at<int>(tile, 12);
        boardPieces::translate(source, shift, 0);
        CopyCanvasRegion(canvas, nullptr, at<int>(self, 0x14)+at<int>(tile, 4),
            at<int>(self, 0x18)+at<int>(tile, 8), at<P>(tile, 0), source);
    });
}

extern "C" void __fastcall RefreshTravelNumber(P self, void *)
{
    int &last = at<int>(self, 0xde);
    if (last == *game<short *>(0x56773d)) return;
    P panel = at<P>(self, 12);
    const auto &box = at<Region>(self, 0xfa);
    at<int>(panel, 0x58) = 1;
    actionIcons::rgb(panel, 0, 0, 0);
    DrawCanvasRectangle(panel, nullptr, box.left, box.top, box.right, box.bottom);
    actionIcons::rgb(panel, 0, 148, 252);
    P font = at<P>(panel, 0x64) = at<P>(self, 0xe6);
    last = *game<short *>(0x56773d);
    char text[16]{};
    _itoa_s(last, text, 10);
    int width = invoke<int>(gameEntry::bitmapTextWidth, font, text);
    invoke(gameEntry::copyBitmapText, panel, box.left+(abs(box.right-box.left)+1-width)/2, box.top+2, text);
}

extern "C" void __fastcall FinishJigsawPanel(P self, void *)
{
    auto show = [&](P archive, char *name, int x, int y) {
        P image = game<P(__cdecl *)(P,char *)>(gameEntry::loadPanelArt)(archive, name);
        if (!image) return;
        BlitCanvas(at<P>(self, 0x101), nullptr, x, y, image);
        {
            controlPaint::Paint paint(nullptr);
            BlitCanvas(paint.canvas, nullptr, at<int>(self, 0x14)+x, at<int>(self, 0x18)+y, image);
        }
        dispatch(image, 0x20, 1);
    };
    char name[32]{};
    sprintf_s(name, "atm%02d.gif", at<int>(self, 0xc87));
    show(game<P>(0x53d8ec), name, 240, 186);
    // Finish the first paint before pumping messages during the pause.
    game<void(__cdecl *)(int,int)>(gameEntry::waitPuzzleInput)(1000, 0);
    show(game<P>(0x53d904), game<char *>(0x53d8f8), 99, 87);
    invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
    invoke(gameEntry::speechInstructions, self, 96, 11, 1);
    invoke(gameEntry::showGamePointer, puzzle::cursor());
    invoke(gameEntry::endDialog, self, 0);
}

extern "C" void __fastcall RefreshTypedLetters(P self, void *, controlPaint::DrawItem *item)
{
    if (item->id != 0x7fc) return;
    int count = std::min(at<int>(self, 0x504), int(strnlen(reinterpret_cast<char *>(self+0x4eb), 21)));
    controlPaint::Paint paint(nullptr);
    Pixel pixel{};
    dispatch(paint.canvas, 0x2c, &pixel, 0xff0000);
    int &column = at<int>(self, 0x500);
    column = 0;
    controlPaint::TextScope text(paint.canvas);
    for (int i = 0; i < count; ++i) {
        P label = at<P>(self, 0x1bd);
        char letter[]{static_cast<char>(self[0x4eb+i]), 0};
        text.draw(at<int>(label, 0x14)+at<int>(self, 0x508)+column*at<int>(self, 0x510),
            at<int>(label, 0x18)+at<int>(self, 0x50c), letter);
        ++column;
    }
}

extern "C" void __fastcall MarkGridTarget(P self, void *, int index, int refresh)
{
    P name = game<P *>(0x540f20)[index];
    int y = 168 + game<P>(0x540fc0)[index];
    auto mark = [&](P canvas, int left, int top) {
        actionIcons::rgb(canvas, 0, 0, 0);
        invoke(gameEntry::copyBitmapText, canvas, left+488, top+y, name);
    };
    // Both the reset and current board must remember solved targets.
    mark(at<P>(self, 0x101), 0, 0);
    mark(at<P>(self, 0x105), 0, 0);
    if (refresh) {
        controlPaint::Paint paint(nullptr);
        puzzle::keyArtwork(paint.canvas);
        at<P>(paint.canvas, 0x64) = at<P>(self, 0x540);
        mark(paint.canvas, at<int>(self, 0x14), at<int>(self, 0x18));
    }
}
}
