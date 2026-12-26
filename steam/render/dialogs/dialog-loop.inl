namespace dialogLoop {
using views::invoke;
using views::dispatch;
using raster::Region;

static void outline(P self, Region box)
{
    if (!display) return;
    controlPaint::Paint paint(self);
    display->outlineOwner = self;
    display->outline = {float(box.left), float(box.top), float(box.width()), float(box.height())};
}
static void dismiss(P self)
{
    if (display && display->outlineOwner == self) display->outlineOwner = nullptr;
}

int run(P self, bool modal, bool wait)
{
    P manager = puzzle::manager();
    P screen = gameView::windows(manager).screen;
    at<P>(self, 0xdd) = at<P>(screen, 0x68);
    at<P>(screen, 0x68) = at<P>(self, 0xd9);
    alignas(4) unsigned char saved[0x13c]{};
    invoke(0x4e1760, saved);
    invoke(0x4d294c, gameView::windows(manager).cursor, saved);
    invoke(gameEntry::setCursor, manager, 5);
    bool created = invoke<int>(0x4c2d8a, self) != 0;
    if (created) {
        if (modal) invoke(gameEntry::takeCapture, self, 0);
        P child = at<P>(self, 0x34);
        P focus = gameView::windows(manager).focus;
        if (modal) dispatch(self, 0x8c);
        for (; child; child = at<P>(child, 0x3c)) {
            if (!(child[0x2d] & 4)) continue;
            dispatch(child, 0xac);
            break;
        }
        dispatch(self, 0xdc);
        if (!at<int>(self, 0x98) && !gameUI::isVisible(self)) {
            invoke(gameEntry::beginWindowPaint, manager, P{});
            if (modal || !(self[0x2c] & 2)) dispatch(self, 0xa4);
            invoke(gameEntry::finishWindowPaint, manager);
        }
        if (wait) {
            if (!modal) gameUI::setFocusCapture(manager, nullptr, 0);
            while (!at<int>(self, 0x84) && (!modal || !gameView::windows(manager).userExitKey))
                DialogDispatch(manager);
            dismiss(self);
            if (modal) gameUI::dropCapture(self);
            dispatch(self, 0xa8, 1);
            if (modal && focus) dispatch(focus, 0xac);
        }
    }
    // The modeless dialog retains its own font while active.
    if (modal || !created) at<P>(screen, 0x68) = at<P>(self, 0xdd);
    invoke(0x4d0ab6, gameView::windows(manager).cursor, saved);
    int result = created && wait ? at<int>(self, 0x88) : 0;
    invoke(0x4e2310, saved);
    return result;
}
}

extern "C" int __fastcall RunModalDialog(P self, void *)
{
    return dialogLoop::run(self, true, true);
}

extern "C" int __fastcall RunModelessDialog(P self, void *, int wait)
{
    return dialogLoop::run(self, false, wait != 0);
}

extern "C" void __fastcall BeginDialogDrag(P self, void *, int x, int y)
{
    using namespace dialogLoop;
    if (self[0xcc]) return;
    auto title = at<Region>(self, 0x9c);
    P manager = puzzle::manager();
    if (x > title.left && x < title.right && y > title.top && y < title.bottom) {
        at<int>(self, 0xbc) = 1;
        bool captured = gameView::windows(manager).capture == self;
        if (captured) gameUI::dropCapture(self);
        at<int>(self, 0xcd) = captured;
        invoke(gameEntry::takeCapture, self, 1);
        at<int>(self, 0xc0) = x;
        at<int>(self, 0xc4) = y;
        at<Region>(self, 0xac) = at<Region>(self, 0x14);
        outline(self, at<Region>(self, 0xac));
    }
    if (!buttonInput::inside(at<Region>(self, 0x14), x, y) && at<int>(manager, 0xb0))
        gameUI::endDialog(self, 2);
}

extern "C" void __fastcall MoveDialogOutline(P self, void *, int x, int y)
{
    using namespace dialogLoop;
    if (!at<int>(self, 0xbc)) return;
    int dx = x - at<int>(self, 0xc0), dy = y - at<int>(self, 0xc4);
    auto &box = at<Region>(self, 0xac);
    box = at<Region>(self, 0x14);
    auto limits = at<Region>(gameView::windows().root, 0x14);
    if (box.left + dx < 0) dx = -box.left;
    if (box.right + dx > limits.right) dx = limits.right - box.right;
    if (box.top + dy < 0) dy = -box.top;
    if (box.bottom + dy > limits.bottom) dy = limits.bottom - box.bottom;
    box.left += dx;
    box.right += dx;
    box.top += dy;
    box.bottom += dy;
    outline(self, box);
}

// Dialog::OnLBUp still calls the exported border method after its last move.
// Dropping the retained outline replaces the old second XOR pass.
extern "C" void __fastcall DismissDialogOutline(P self, void *, raster::Region)
{
    dialogLoop::dismiss(self);
}
