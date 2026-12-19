namespace panes
{
enum State { Closed = 2, Preview = 3, Open = 5, Pinned = 6, Leaving = 7, Folding = 8, Docked = 9 };
static int &state(P self) { return at<int>(self, 0x90); }
static void move(P self, unsigned offset)
{
    auto &bounds = at<raster::Region>(self, offset);
    views::dispatch(self, 0xbc, bounds.left, bounds.top);
    views::dispatch(self, 0xc0, bounds.right, bounds.bottom, 1);
}

static void releaseBackground(P self, bool restore)
{
    P &image = at<P>(self, 0x10);
    if (restore && image) {
        P canvas = views::invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), self);
        game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(canvas);
        BlitCanvas(canvas, nullptr, at<int>(self, 0xd0), at<int>(self, 0xd4), image);
        views::invoke(gameEntry::finishWindowPaint, puzzle::manager());
    }
    puzzle::dispose(image);
    image = nullptr;
    at<int>(self, 12) = 0;
}
}

extern "C" void __fastcall FoldPane(P self, void *, int animate)
{
    using views::invoke;
    using views::dispatch;
    int &state = panes::state(self);
    if (state != panes::Open && state != panes::Leaving) return;
    invoke(0x4073f8, self);
    dispatch(self, 0xf0);
    state = panes::Folding;
    invoke(gameEntry::setCursor, puzzle::manager(), 5);
    if (at<int>(self, 0x94)) {
        if (state != panes::Docked) {
            dispatch(self, 0xe8);
            dispatch(self, 0xec, animate);
            panes::move(self, 0xc0);
            state = panes::Docked;
        }
    } else {
        dispatch(self, 0x100);
        dispatch(self, 0xec, animate);
        panes::move(self, 0xa0);
        state = panes::Closed;
        panes::releaseBackground(self, false);
    }
    dispatch(at<P>(self, 0x30), 0xac);
    dispatch(self, 0xf4);
    *game<int *>(0x53ea1c) = 1;
}

extern "C" void __fastcall StartPanePreview(P self, void *)
{
    using views::invoke;
    int &state = panes::state(self);
    if (state == panes::Preview) return;
    P manager = puzzle::manager();
    if (*game<P>(0x567735) || at<int>(panelCommands::mainPanel(), 0x108)) {
        P canvas = invoke<P>(gameEntry::beginWindowPaint, manager, P{});
        at<P>(self, 0x10) = invoke<P>(gameEntry::extractCanvasRegion, canvas, at<raster::Region>(self, 0xd0));
        invoke(gameEntry::finishWindowPaint, manager);
        at<int>(self, 12) = 1;
    }
    if (state == panes::Closed) panes::move(self, 0xb0);
    state = panes::Preview;
    at<int>(self, 0xe4) = 4;
    invoke(0x4c80db, manager, 100, 0xa00, self);
    views::dispatch(self, 0x74, 1);
}

extern "C" void __fastcall StopPanePreview(P self, void *, int restore)
{
    int &state = panes::state(self);
    if (state != panes::Preview) return;
    if (at<int>(self, 0x94)) state = panes::Docked;
    else {
        panes::move(self, 0xa0);
        state = panes::Closed;
        if (restore) panes::releaseBackground(self, true);
    }
    at<int>(self, 0xe4) = 0;
    views::invoke(gameEntry::killTimer, puzzle::manager(), 0xa00, self);
}

namespace panes
{
static int updateHover(P self, int hit)
{
    int &hover = at<int>(self, 0x98);
    if (hit && !hover) {
        hover = 1;
        views::invoke(gameEntry::setCursor, puzzle::manager(), 5);
        at<int>(gameAbi::slot(gameSlot::rootView), 0xa4) = 0xabcd;
    }
    hover = hit;
    return hit;
}
}

extern "C" int __fastcall HoverCommandPane(P self, void *, int x, int y)
{
    if (self[0x2c] & 8) return 0;
    int hit;
    switch (panes::state(self)) {
    case panes::Open: case panes::Pinned:
        hit = views::invoke<int>(0x4473f1, at<P>(self, 0xec), x, y);
        if (!hit && panes::state(self) != panes::Pinned) views::invoke(0x40739d, self);
        break;
    case panes::Leaving:
        hit = views::invoke<int>(0x4473f1, at<P>(self, 0xec), x, y);
        if (hit) views::invoke(0x4073f8, self);
        else if (y > at<int>(self, 0xdc) + 60) FoldPane(self, nullptr, 1);
        break;
    default:
        hit = buttonInput::inside(at<raster::Region>(self, 0xa0), x, y);
        if (hit && panes::state(self) == panes::Closed) StartPanePreview(self, nullptr);
        else if (!hit && panes::state(self) == panes::Preview) StopPanePreview(self, nullptr, 1);
    }
    return panes::updateHover(self, hit);
}
