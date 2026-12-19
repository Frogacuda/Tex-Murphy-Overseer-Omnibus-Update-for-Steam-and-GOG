namespace vscroll {
using views::invoke;
using views::dispatch;
using raster::Region;
enum Part { Outside, Up, Down, Thumb, Previous, Next };
struct State {
    int pressed, minimum, maximum, value, original, top, bottom, page, dragX, inset;
};
State &state(P self) { return at<State>(self, 0xbc); }

int hit(P self, int x, int y)
{
    auto &s = state(self);
    Region box = at<Region>(self, 0x14);
    if (x < box.left - 5 || x > box.right + 5 || y < box.top - 5 || y > box.bottom + 5)
        return Outside;
    if (s.pressed == Thumb) return Thumb;
    int local = x < box.left ? 0 : x > box.right ? box.right - box.left : x - box.left;
    if (P up = at<P>(self, 0x84)) {
        if (y <= box.top + abs(at<int>(self, 0xa0) - at<int>(self, 0x98)) &&
            !dispatch<int>(up, 0x34, local, y - box.top)) return Up;
    } else if (y <= box.top + box.width() - 2) return Up;
    if (y < s.top) return Previous;
    if (y <= s.bottom) return Thumb;
    if (P down = at<P>(self, 0x8c)) {
        int start = box.bottom - abs(at<int>(self, 0xb0) - at<int>(self, 0xa8));
        if (y >= start && !dispatch<int>(down, 0x34, local, y - start + 1)) return Down;
    } else if (y >= box.bottom - box.width() - 2) return Down;
    return Next;
}

void arrow(P self, P canvas, int part, int released)
{
    auto &s = state(self);
    if (part == Up && (released || s.value > s.minimum)) invoke(0x4ddc2b, self, canvas, released);
    if (part == Down && (released || s.value < s.maximum - s.page)) invoke(0x4de4ec, self, canvas, released);
}

void advance(State &s, int part)
{
    switch (part) {
    case Up: --s.value; break;
    case Down: ++s.value; break;
    case Previous: s.value -= s.page; break;
    case Next: s.value += s.page; break;
    }
    if (s.value > s.maximum - s.page) s.value = s.maximum - s.page;
    if (s.value < s.minimum) s.value = s.minimum;
}

void changed(P self, int before)
{
    if (before != state(self).value) dispatch(at<P>(self, 0x30), 0x18, self, 400);
}

void drag(P self, P canvas, int y)
{
    auto &s = state(self);
    Region box = at<Region>(self, 0x14);
    int half = box.width() / 2;
    int start = box.top + box.width() + half;
    int travel = box.height() - 3 * box.width();
    if (self[0xe4]) {
        P track = at<P>(self, 0x88), thumb = at<P>(self, 0x90);
        if (!track || !thumb) return;
        travel = at<int>(track, 12) - at<int>(thumb, 12);
        start = box.top + abs(at<int>(self, 0xa0) - at<int>(self, 0x98)) + 1 + s.inset + at<int>(thumb, 12) / 2;
    }
    if (travel <= 0) return;
    if (y < start) y = start;
    if (y > start + travel) y = start + travel;
    int before = s.value;
    s.value = s.minimum + int((static_cast<long long>(s.maximum) - s.page - s.minimum) * (y - start) / travel);
    advance(s, Outside);
    dispatch(self, 0xb4);
    if (!self[0xe4]) {
        int previous = invoke<int>(gameEntry::selectCanvasRaster, canvas, 1, -1);
        at<unsigned>(canvas, 0x90) = *game<unsigned *>(0x594008);
        at<int>(canvas, 0x58) = 0;
        invoke(gameEntry::drawCanvasRectangle, canvas, box.left + 1, y - half - 1, box.right - 1, y + half);
        invoke(gameEntry::selectCanvasRaster, canvas, previous, -1);
    }
    changed(self, before);
}
}

extern "C" P __fastcall InitVerticalScroll(P self, void *, int x, int y, int width, int height,
                                           P parent, int id, unsigned style)
{
    at<raster::Region>(self, 0x14) = {};
    at<P>(self, 0) = game<P>(0x52a000);
    at<P>(self, 12) = nullptr;
    views::invoke(0x4bedc8, self, P{}, x, y, 13, height, parent, id, style);
    at<raster::Region>(self, 0x94) = {};
    at<raster::Region>(self, 0xa4) = {};
    at<P>(self, 0) = game<P>(0x52e8b0);
    if (width) views::invoke(gameEntry::windowSize, self, x + width - 1, y + height - 1, 1);
    auto &s = vscroll::state(self);
    s.pressed = s.minimum = s.maximum = s.value = s.original = 0;
    s.top = s.bottom = -1;
    at<int>(self, 0xe9) = 0;
    for (int offset = 0x84; offset <= 0x90; offset += 4) at<P>(self, offset) = nullptr;
    at<int>(self, 0xe5) = 0;
    self[0xe4] = 0;
    return self;
}

extern "C" int __fastcall HitVerticalScroll(P self, void *, int x, int y)
{
    return vscroll::hit(self, x, y);
}

extern "C" void __fastcall PressVerticalScroll(P self, void *, int x, int y)
{
    using namespace vscroll;
    if (self[0x2c] & 8) return;
    invoke(gameEntry::takeCapture, self, 0);
    auto &s = state(self);
    s.pressed = hit(self, x, y);
    P manager = puzzle::manager();
    P canvas = invoke<P>(gameEntry::beginWindowPaint, manager, self);
    arrow(self, canvas, s.pressed, 0);
    if (s.pressed == Thumb) {
        s.original = s.value;
        s.dragX = x;
    } else if (s.pressed) {
        invoke(0x4c80db, manager, 250, 0, self);
        at<int>(self, 0xed) = at<int>(self, 0xe9) = 1;
    }
    invoke(gameEntry::finishWindowPaint, manager);
}

extern "C" void __fastcall DragVerticalScroll(P self, void *, int x, int y)
{
    using namespace vscroll;
    auto &s = state(self);
    if (!s.pressed) return;
    int part = hit(self, x, y);
    P canvas = invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), self);
    if (s.pressed == Thumb) drag(self, canvas, y);
    else arrow(self, canvas, s.pressed, part && part != s.pressed);
    invoke(gameEntry::finishWindowPaint, puzzle::manager());
}

extern "C" void __fastcall ReleaseVerticalScroll(P self, void *, int x, int y)
{
    using namespace vscroll;
    auto &s = state(self);
    int before = s.value;
    P manager = puzzle::manager();
    if (at<int>(self, 0xe9)) {
        invoke(gameEntry::killTimer, manager, 0, self);
        at<int>(self, 0xe9) = 0;
    }
    if (at<P>(manager, 16) == self) invoke(gameEntry::dropCapture, self);
    int part = hit(self, x, y);
    P canvas = invoke<P>(gameEntry::beginWindowPaint, manager, self);
    arrow(self, canvas, part, 1);
    invoke(gameEntry::finishWindowPaint, manager);
    advance(s, part == s.pressed ? part : Outside);
    if (before != s.value || s.pressed == Thumb) dispatch(self, 0xb4);
    changed(self, before);
    s.pressed = Outside;
}

extern "C" void __fastcall RepeatVerticalScroll(P self, void *, int)
{
    using namespace vscroll;
    auto &s = state(self);
    int before = s.value;
    P manager = puzzle::manager();
    if (at<int>(self, 0xed)) {
        invoke(gameEntry::killTimer, manager, 0, self);
        at<int>(self, 0xed) = 0;
        invoke(0x4c80db, manager, 100, 0, self);
    }
    POINT point{};
    if (!GetPoint(&point)) return;
    int part = hit(self, point.x, point.y);
    if (part != s.pressed) return;
    advance(s, part);
    if (before != s.value) dispatch(self, 0xb4);
    if (part == Up || part == Down) {
        P canvas = invoke<P>(gameEntry::beginWindowPaint, manager, self);
        arrow(self, canvas, part, 0);
        invoke(gameEntry::finishWindowPaint, manager);
    }
    changed(self, before);
}
