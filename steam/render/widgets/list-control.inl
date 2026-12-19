namespace listControl {
struct State {
    int count, selection, top, visible, rowHeight;
    int indexSize, indexIncrement, memorySize, memoryIncrement, used, selected;
    int *offsets;
    int sortIndex, sortLength, caseSort, selectOnMove, captured;
    int sortDirection, repeatTimer, comboCaptured, noCopyScroll;
    P items, scrollBar;
    int hideScrollBar;
};
static_assert(sizeof(State) == 0x60);
State &state(P self) { return at<State>(self, 0x84); }

void empty(State &s)
{
    s.count = s.selected = s.top = 0;
    s.selection = -1;
}

void initStorage(P self)
{
    auto &s = state(self);
    s.indexSize = s.memorySize = s.used = 0;
    s.offsets = nullptr;
    s.items = nullptr;
    views::invoke(0x4e3ab2, self);
    views::invoke(0x4e3b4f, self);
}

void stopTimer(P self)
{
    views::invoke(gameEntry::killTimer, puzzle::manager(), 0, self);
    state(self).repeatTimer = 0;
}
}

extern "C" P __fastcall InitListControl(P self, void *, int x, int y, int w, int h, P parent,
                                         int id, unsigned style)
{
    using views::invoke;
    at<raster::Region>(self, 0x14) = {};
    at<P>(self, 0) = game<P>(0x52a000);
    at<int>(self, 12) = 0;
    invoke(0x4bec1f, self, x, y, w, h, parent, id, style);
    at<P>(self, 0) = game<P>(0x52ea70);
    auto &s = listControl::state(self);
    s = {};
    listControl::empty(s);
    s.selectOnMove = 1;
    P screen = at<P>(puzzle::manager(), 0x1c);
    s.rowHeight = (*at<P *>(screen, 0x68))[9] + 2;
    s.visible = (h - 2) / s.rowHeight;
    h = s.visible * s.rowHeight + 2;
    invoke(gameEntry::windowSize, self, x + w - 1, y + h - 1, 1);
    s.sortLength = 99999;
    int width = 2 * *game<int *>(0x55ea98);
    P bar = views::allocate(0xf1);
    if (bar) invoke(0x4dc110, bar, x + w - width, y, width, h, self, 4321, style & 2);
    s.scrollBar = bar;
    s.indexIncrement = 32;
    s.memoryIncrement = 500;
    listControl::initStorage(self);
    invoke(0x4c126f, self);
    memcpy(self + 0x71, self + 0x56, 3);
    memset(self + 0x74, 0xf0, 3);
    return self;
}

extern "C" int __fastcall ResetListControl(P self, void *, int release)
{
    using views::invoke;
    auto &s = listControl::state(self);
    if (invoke<int>(gameEntry::isVisible, self)) {
        P canvas = invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), self);
        auto bounds = at<raster::Region>(self, 0x14);
        if (!s.hideScrollBar) bounds.right -= 2 * *game<int *>(0x55ea98);
        at<int>(canvas, 0x58) = 1;
        Pixel color{};
        views::dispatch<Pixel *>(canvas, 0x2c, &color, at<unsigned>(self, 0x50) & 0xffffff);
        invoke(gameEntry::drawCanvasRectangle, canvas, bounds.left + 1, bounds.top + 1, bounds.right - 1, bounds.bottom - 1);
        invoke(gameEntry::finishWindowPaint, puzzle::manager());
    }
    listControl::empty(s);
    if (release) {
        auto freeBuffer = game<void(__cdecl *)(void *)>(gameEntry::freeGameObject);
        if (s.items) freeBuffer(s.items);
        if (s.offsets) freeBuffer(s.offsets);
        listControl::initStorage(self);
    }
    invoke(0x4e5827, self);
    return 0;
}

extern "C" void __fastcall ReleaseListControl(P self, void *, int x, int y)
{
    using views::invoke;
    auto &s = listControl::state(self);
    if (s.repeatTimer) listControl::stopTimer(self);
    bool combo = (self[0x2f] & 0x80) != 0;
    if (combo && !s.comboCaptured && !buttonInput::inside(at<raster::Region>(self, 0x14), x, y)) {
        s.comboCaptured = 1;
        invoke(gameEntry::dropCapture, self);
        invoke(gameEntry::takeCapture, self, 0);
        return;
    }
    if (s.captured) invoke(gameEntry::dropCapture, self);
    s.captured = 0;
    if (combo) {
        views::dispatch(self, 0xd4);
        views::dispatch(at<P>(self, 0x30), 0x18, self, 501);
    }
}

extern "C" void __fastcall ScrollListTimer(P self, void *, int)
{
    auto &s = listControl::state(self);
    if (!s.captured) {
        listControl::stopTimer(self);
        return;
    }
    POINT p{};
    if (!GetPoint(&p) || !s.rowHeight) return;
    auto box = at<raster::Region>(self, 0x14);
    if (p.x < box.left || p.x > box.right) return;
    int row = (p.y - box.top - 1) / s.rowHeight;
    if (p.y >= box.top && row < s.visible) return;
    int oldTop = s.top, oldSelection = s.selection;
    int delta = row <= 0 ? -1 : 1;
    s.top += delta;
    s.selection += delta;
    if (s.selection < 0) s.selection = 0;
    if (s.selection >= s.count) s.selection = s.count - 1;
    if (s.top > s.count - s.visible) s.top = s.count - s.visible;
    if (s.top < 0) s.top = 0;
    if (oldTop == s.top && oldSelection == s.selection) return;
    views::invoke(gameEntry::updateListRows, self, oldSelection, oldTop);
    views::invoke(0x4e5827, self);
    if (self[0x2c] & 1) views::dispatch(at<P>(self, 0x30), 0x18, self, 500);
}
