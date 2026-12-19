namespace buttonInput
{
static void notify(P self, int event)
{
    P parent = at<P>(self, 0x30);
    at<gameAbi::Method<void, P, int>>(at<P>(parent, 0), 0x18)(parent, self, event);
}

static void drop(P self)
{
    if (self[0x90]) {
        views::invoke(gameEntry::dropCapture, self);
        self[0x90] = 0;
    }
}

static void stop(P self)
{
    views::invoke(gameEntry::killTimer, gameAbi::slot(gameSlot::windows), 0, self);
    self[0x96] = 0;
}

static void inset(P self, raster::Region &area)
{
    if (at<int>(self, 0x84) && self[0x94]) {
        area.right -= *game<int *>(0x55ea9c);
        area.bottom -= *game<int *>(0x55ea9c);
    }
}

static bool inside(raster::Region r, int x, int y)
{
    return x >= r.left && x <= r.right && y >= r.top && y <= r.bottom;
}

// A synchronous parent callback can dismiss the dialog or change the latch.
static bool latch(P self, unsigned char before, unsigned char value)
{
    __try {
        if (self[0xa1] != before) return false;
        self[0xa1] = value;
        return true;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ?
                EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
}

static void press(P self, int x, int y, bool twice)
{
    if (!views::invoke<int>(gameEntry::isVisible, self) || (self[0x92] & 16) ||
        (self[0x2c] & 10) || self[0x9f]) return;
    auto bounds = at<raster::Region>(self, 0x14);
    inset(self, bounds);
    if (x > bounds.right || y > bounds.bottom) return;
    self[0x90] = 1;
    views::invoke(gameEntry::takeCapture, self, 0);
    bool repeat = self[0xa7] == 1;
    unsigned char previous = self[0xa1];
    if (!(self[0x2c] & 8) && !(self[0x92] & 16)) {
        if (!twice) views::invoke(gameEntry::drawPressButton, self, 4);
        if (self[0x2d] & 16) notify(self, twice ? 103 : 101);
    } else self[0xa0] = !twice;
    if (twice) self[0xa1] = 1;
    else if (!latch(self, previous, 1)) return;
    if (repeat && !self[0x96]) {
        self[0x95] = self[0x96] = 1;
        at<int>(self, 0x103) = at<int>(self, 0xff);
        views::invoke(0x4c80db, gameAbi::slot(gameSlot::windows), 250, 0, self);
    }
}
}

extern "C" void __fastcall PressButton(P self, void *, int x, int y)
{
    buttonInput::press(self, x, y, false);
}

extern "C" void __fastcall DoubleClickButton(P self, void *, int x, int y)
{
    buttonInput::press(self, x, y, true);
}

extern "C" void __fastcall ReleaseButton(P self, void *, int, int)
{
    using namespace buttonInput;
    unsigned char previous = self[0xa1];
    if (self[0x92] & 16) return;
    if (self[0x96]) {
        stop(self);
        self[0x95] = 0;
    }
    if (at<P>(self, 0xa3) && self[0x91]) {
        views::invoke(0x4cd515, self);
        self[0x91] = 0;
    }
    if ((self[0x2c] & 10) || self[0x9f]) return;
    bool clicked = self[0xa0] != 0;
    if (clicked) {
        views::invoke(gameEntry::drawPressButton, self, 2);
        if (self[0x2d] & 16) notify(self, 102);
    }
    drop(self);
    if (clicked) {
        self[0xa2] = 1;
        notify(self, 100);
    }
    latch(self, previous, 0);
}

extern "C" void __fastcall TrackButton(P self, void *, int x, int y)
{
    using namespace buttonInput;
    if (!views::invoke<int>(gameEntry::isVisible, self) || (self[0x92] & 16) || (self[0x2c] & 8)) return;
    auto bounds = at<raster::Region>(self, 0x14);
    P parent = at<P>(self, 0x30);
    at<gameAbi::Method<void, int, int>>(at<P>(parent, 0), 0x5c)(parent, x, y);
    inset(self, bounds);
    bool over = inside(bounds, x, y);
    if (at<P>(self, 0xa3)) {
        if (!over && self[0x91]) {
            views::invoke(0x4cd515, self);
            self[0x91] = 0;
            drop(self);
        } else if (over && !self[0x91]) {
            views::invoke(0x4ccf59, self);
            self[0x91] = 1;
            if (!self[0x90]) views::invoke(gameEntry::takeCapture, self, 0);
            self[0x90] = 1;
        }
    }
    if (!self[0xc4] || (GetAsyncKeyState(VK_LBUTTON) >= 0 && GetAsyncKeyState(VK_RBUTTON) >= 0)) return;
    if (!over && self[0xa0]) {
        views::invoke(gameEntry::drawPressButton, self, 2);
        if (self[0x96]) stop(self);
        drop(self);
        if (self[0x2d] & 16) notify(self, 102);
    } else if (over && !self[0xa0]) {
        views::invoke(gameEntry::drawPressButton, self, 4);
        if (!self[0x90]) views::invoke(gameEntry::takeCapture, self, 0);
        self[0x90] = 1;
        if (self[0x2d] & 16) notify(self, 101);
    }
}

extern "C" void __fastcall RepeatButton(P self, void *, int)
{
    P manager = gameAbi::slot(gameSlot::windows);
    if (self[0x95]) {
        int &delay = at<int>(self, 0x103);
        if (delay) --delay;
        else {
            views::invoke(gameEntry::killTimer, manager, 0, self);
            self[0x95] = 0;
            views::invoke(0x4c80db, manager, 100, 0, self);
        }
        return;
    }
    POINT point{};
    if (!GetPoint(&point) || !buttonInput::inside(at<raster::Region>(self, 0x14), point.x, point.y)) return;
    views::invoke(gameEntry::beginWindowPaint, manager, self);
    views::invoke(gameEntry::drawPressButton, self, 2);
    views::invoke(gameEntry::drawPressButton, self, 4);
    views::invoke(gameEntry::finishWindowPaint, manager);
    buttonInput::notify(self, 100);
}

extern "C" void __fastcall CheckboxKey(P self, void *, int key)
{
    if (self[0x2c] & 10) return;
    if (!at<int>(self, 0x8c)) {
        if (key == VK_SPACE) {
            int &checked = at<int>(self, 0x84);
            checked = !checked;
            views::invoke(0x4d7a36, self);
            buttonInput::notify(self, checked ? 200 : 201);
            return;
        }
        if (key >= VK_LEFT && key <= VK_DOWN) {
            bool previous = key == VK_LEFT || key == VK_UP;
            P sibling = at<P>(self, previous ? 0x40 : 0x3c);
            if (sibling && (sibling[0x2c] & 64) && !((previous ? self : sibling)[0x2c] & 32))
                at<gameAbi::Method<void>>(at<P>(sibling, 0), 0xac)(sibling);
            return;
        }
    }
    P parent = at<P>(self, 0x30);
    at<gameAbi::Method<void, int>>(at<P>(parent, 0), 0x30)(parent, key);
}
