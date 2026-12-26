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
    if (display) {
        P root=gameAbi::slot(gameSlot::rootView);
        auto mode=root && owner==at<P>(root,0xc4) ? captionMode(owner) : CaptionMode::authored;
        display->narration.begin(owner,raster::state(canvas).width,raster::state(canvas).height,display->view(),mode);
    }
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
                            raster::state(canvas).penX,raster::state(canvas).penY);
}
OV_FAILURE_VOID
