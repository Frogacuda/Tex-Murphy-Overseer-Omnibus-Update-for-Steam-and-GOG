// Intercept the shared paragraph paint instead of identifying speakers
// by script call site. A blank record must remove the preceding glyphs.
extern "C" void __fastcall VoicePaint(P owner, void *, int flags)
try
{
    auto d = display.get();
    bool previous = d && d->narration.owner==owner;
    if (previous) d->narration.clear();
    game<gameAbi::Method<void,int>>(0x49ad95)(owner,flags);
    if (previous && display.get()==d && d->narration.ink.empty()) {
        d->narration.remove(owner);
        d->present(false);
    }
}
OV_FAILURE_VOID
extern "C" void __fastcall VoiceReset(P owner, void *, P text, int flags)
try
{
    auto d = display.get();
    bool previous = d && d->narration.remove(owner);
    at<gameAbi::Method<void,P,int>>(at<P>(owner,0),0xc8)(owner,text,flags);
    if (previous && display.get()==d) d->present(false);
}
OV_FAILURE_VOID
extern "C" void __fastcall VoiceBackground(P owner, void *, P canvas)
try
{
    if (display)
        display->narration.begin(owner,at<int>(canvas,8),at<int>(canvas,12),display->puzzle,display->examine);
}
OV_FAILURE_VOID
extern "C" void __fastcall VoiceShadow(P canvas, void *, char *text, int flags)
try
{
    // The transparent plane generates the outline from glyph coverage.
    if (!display || !display->narration.owner)
        game<gameAbi::Method<void,char *,int>>(gameEntry::drawText)(canvas,text,flags);
}
OV_FAILURE_VOID
extern "C" void __fastcall VoiceText(P canvas, void *, char *text, int flags)
try
{
    auto draw = [&] { game<gameAbi::Method<void,char *,int>>(gameEntry::drawText)(canvas,text,flags); };
    if (!display || !display->narration.owner) return draw();
    display->narration.line([&](int j) { return canvasRow(canvas,j); },draw,
                            at<int>(canvas,0x4c),at<int>(canvas,0x50));
}
OV_FAILURE_VOID
// MovieSequenceView used to erase the entire bottom band before drawing
// a cue. During travel the panel can already be on that same canvas.
static bool separateSubtitles(P canvas)
{
    return display && display->movieDialog && at<int>(canvas, 8) >= 800 && at<int>(canvas, 12) == 600;
}
extern "C" void __fastcall SubtitleClear(P canvas, void *, int x, int y, int right, int bottom)
try
{
    if (separateSubtitles(canvas))
        return display->subtitles.clear();
    game<gameAbi::Method<void, int, int, int, int>>(gameEntry::drawCanvasRectangle)(canvas, x, y, right, bottom);
}
OV_FAILURE_VOID
extern "C" void __fastcall SubtitleLine(P canvas, void *, char *text, int flags)
try
{
    auto draw = [&] { game<gameAbi::Method<void, char *, int>>(gameEntry::drawText)(canvas, text, flags); };
    auto d = display.get();
    if (!separateSubtitles(canvas) ||
        at<int>(canvas, 0x4c) != 80 || at<int>(canvas, 0x50) < 500 || at<int>(canvas, 0x50) > 545)
        return draw();
    d->subtitles.paint([&](int y) { return canvasRow(canvas, y); }, draw);
}
