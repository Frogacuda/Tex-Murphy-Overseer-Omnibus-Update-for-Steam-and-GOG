namespace capturedInput
{
// Temporarily release capture for child hit testing. A child's mouse move
// can synchronously enter the same parent again during dispatch.
static void forward(P panel, int x, int y, unsigned event, int remember = 0,
                    int *busy = nullptr, bool backgroundPress = false)
{
    if (busy && *busy) return;
    P manager = puzzle::manager();
    views::invoke(gameEntry::setFocusCapture, manager, nullptr, 0);
    P child = views::invoke<P>(gameEntry::findWindowAtPoint, manager, panel, x, y);
    if (child && child != panel) {
        if (busy) *busy = 1;
        views::dispatch(child, event, x, y);
        if (busy) *busy = 0;
        if (remember) at<P>(panel, remember) = child;
    } else if (backgroundPress) {
        views::invoke(0x49814a, panel, x, y);
    }
    views::invoke(gameEntry::setFocusCapture, manager, panel, 1);
    views::dispatch(panel, 0xac);
}

extern "C" void __fastcall NamePress(P panel, void *, int x, int y)
{
    if (panel[0xc9f] & 1) forward(panel, x, y, 0x38);
}

extern "C" void __fastcall NameRelease(P panel, void *, int x, int y)
{
    if (panel[0xc9f] & 1) forward(panel, x, y, 0x3c);
}

extern "C" void __fastcall PageRelease(P panel, void *, int x, int y)
{
    forward(panel, x, y, 0x3c, 0x51c);
}

extern "C" void __fastcall PageHover(P panel, void *, int x, int y)
{
    forward(panel, x, y, 0x5c, 0x51c, game<int *>(0x53fe54));
}

extern "C" void __fastcall ListPageHover(P panel, void *, int x, int y)
{
    forward(panel, x, y, 0x5c, 0x4e3, game<int *>(0x540438));
}

extern "C" void __fastcall GalleryPress(P panel, void *, int x, int y)
{
    forward(panel, x, y, 0x38, 0, nullptr, true);
}

extern "C" void __fastcall GalleryHover(P panel, void *, int x, int y)
{
    forward(panel, x, y, 0x5c, 0, game<int *>(0x540e78));
}
}
