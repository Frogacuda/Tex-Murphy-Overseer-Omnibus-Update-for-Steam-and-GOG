// Indexed puzzle art can expand the same magenta to FF00FF or FC00FC.
// Skip the key when composing the piece into its backing canvas. Waiting
// until the screen copy loses the artwork beneath it and leaves stale pixels.
extern "C" void __fastcall PieceBlit(P dst, void *, int x, int y, P src)
try
{
    int w = at<int>(src, 8), h = at<int>(src, 12);
    int depth = at<int>(src, 16);
    Pixel *palette = depth == 8 ? at<Pixel *>(src, 0x94) : nullptr;
    if ((!palette && depth != 32) || at<int>(dst, 16) != 32 ||
        (at<unsigned short>(dst, 0x5e) & 0xf8) != 8 ||
        x < 0 || y < 0 || w > at<int>(dst, 8) - x || h > at<int>(dst, 12) - y)
        return game<gameAbi::Method<void, int, int, P>>(gameEntry::blitCanvas)(dst, x, y, src);

    Pixel key = at<Pixel>(dst, 0xd4);
    for (int j = 0; j < h; ++j)
    {
        DragOverlay::SpriteRow row{canvasRow(src, j), palette, 0};
        Pixel *out = canvasRow(dst, y + j) + x;
        for (int i = 0; i < w; ++i)
        {
            Pixel color = row[i];
            if (!matchesPaletteKey(color, key))
                out[i] = color & 0xffffffu;
        }
    }
}
OV_FAILURE_VOID

// Run the module with the dimensions used by its native layout. Keep
// the backing allocation and row pitch intact. Score, captions and
// pointer limits then share the same coordinates as the puzzle art.
extern "C" void WINAPI PuzzleModule(P entry, int first, int second)
try
{
    using Module = void(__cdecl *)(int,int);
    auto run = at<Module>(entry, 0);
    // Four unused table entries point to the same empty routine.
    // They have no artwork and must leave the current frame alone.
    if (run == game<Module>(0x41424c))
        return run(first, second);
    auto d = display.get();
    P manager = gameAbi::slot(gameSlot::windows);
    P canvas = manager ? gameView::windows(manager).screen : nullptr;
    const auto board=ViewSpace::original();
    if (!d || !canvas || d->page == Page::Board || d->w < board.w || d->h < board.h)
        return run(first, second);
    if (d->heldPuzzle) d->resetBackdrop();
    PageScope scope(*d,Page::Board);
    run(first, second);
    if (scope.valid())
    {
        // Remove the software cursor before taking the still. Redraw it
        // on the restored canvas so its save-under follows the new layout.
        P cursor = gameView::windows(manager).cursor;
        bool visible = cursor && at<int>(cursor, 0x38) == 0x82 && at<int>(cursor, 0x34) == 1;
        if (visible) game<gameAbi::Method<void, int>>(gameEntry::hidePointerView)(cursor, 1);
        d->retainArtwork([&](unsigned line) { return d->primary.data() + line * d->w; }, 0, 0, true);
        scope.restore();
        if (visible) game<void(__fastcall *)(P)>(gameEntry::showGamePointer)(cursor);
    }
}
OV_FAILURE_VOID
