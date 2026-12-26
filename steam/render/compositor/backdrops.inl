// The notebook substitutes a character JPEG for the preceding clip.
// Keep that authored pose on the DVD plane, independent of UI dimensions.

extern "C" void __fastcall NotebookStill(P dst, void *, int x, int y, int right, int bottom, P src, int sx, int sy,
                                         int sr, int sb)
try
{
    if (!display || !dst || !src || at<int>(src, 8) != 720 || at<int>(src, 12) != 480 || at<int>(src, 16) != 32 ||
        at<int>(dst, 16) != 32 || at<int>(dst, 8) != int(display->w) || at<int>(dst, 12) != int(display->h))
    {
        game<gameAbi::Method<void, int, int, int, int, P, int, int, int, int>>(0x4a92cd)(dst, x, y, right, bottom, src,
                                                                                         sx, sy, sr, sb);
        return;
    }
    auto &d = *display;
    d.holdStill([&](int line) { return canvasRow(src, line); });
    // BeginPaint has locked the primary. Clear its previous backdrop
    // before Window::Show paints the notebook controls.
    for (unsigned line = 0; line < d.h; line++)
        std::fill_n(canvasRow(dst, line), d.w, transparent);
}
OV_FAILURE_VOID
extern "C" void __fastcall Backdrop(P canvas, void *, int x, int y, int right, int bottom)
try
{
    if (display)
    {

        right = int(display->w) - 1;
        bottom = int(display->h) - 1;
    }
    game<gameAbi::Method<void, int, int, int, int>>(gameEntry::drawCanvasRectangle)(canvas, x, y, right, bottom);
}
OV_FAILURE_VOID
extern "C" void __fastcall TitleBackdrop(P canvas, void *, int x, int y, int right, int bottom)
try
{
    if (display)
    {
        display->resetBackdrop();
        display->menu = true;
    }
    Backdrop(canvas, nullptr, x, y, right, bottom);
}
OV_FAILURE_VOID
// Preserve the original palette conversion, then separate just the title
// from the full-width UI. The compositor scales each layer exactly once.
extern "C" void __fastcall TitleArt(P dst, void *, int x, int y, P src, int l, int t, int r, int b)
try
{
    game<gameAbi::Method<void, int, int, P, int, int, int, int>>(gameEntry::copyCanvasRegion)(dst, x, y, src, l, t, r, b);
    constexpr auto art=native::ViewSpace::original();
    if (!display || !src || at<int>(src, 8) != int(art.w) || at<int>(src, 12) != int(art.h) || x < 0 || y < 0 ||
        unsigned(x) + art.w > display->w || unsigned(y) + art.h > display->h || at<int>(dst, 16) != 32)
        return;
    auto &d = *display;
    d.retainArtwork([&](unsigned line) { return canvasRow(dst, line); }, x, y, false);
    report("title 640 x 480, independent backdrop");
}
OV_FAILURE_VOID
