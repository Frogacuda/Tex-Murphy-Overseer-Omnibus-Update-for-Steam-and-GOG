namespace hscroll {
enum Part { None, Left, Right, Thumb, PageLeft, PageRight };

void advance(P self, int part)
{
    int &position = at<int>(self, 0x9c);
    int pressed = at<int>(self, 0x90);
    int page = at<int>(self, 0xac);
    if (part == pressed) {
        switch (part) {
        case Left: --position; break;
        case Right: ++position; break;
        case PageLeft: position -= page; break;
        case PageRight: position += page; break;
        }
    }
    int high = at<int>(self, 0x98) - page;
    if (position > high) position = high;
    if (position < at<int>(self, 0x94)) position = at<int>(self, 0x94);
}

struct Travel {
    int start, length;
    explicit Travel(raster::Region bounds)
    {
        int h = abs(bounds.bottom - bounds.top)+1;
        int w = abs(bounds.right - bounds.left)+1;
        start = bounds.left + h + h/2;
        length = w > 3*h ? w-3*h+2 : 0;
    }
};

static void arrow(P self, P canvas, int x, int y, bool released, int direction)
{
    using views::invoke;
    int size = abs(at<int>(self, 0x20) - at<int>(self, 0x18));
    raster::Region box{x, y, x+size-2, y+size-2};
    invoke(released ? gameEntry::raiseBorder : gameEntry::lowerBorder, self, canvas, box);
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    controlPaint::pen(self, canvas, 0x50);
    raster::state(canvas).filled = 1;
    invoke(gameEntry::drawCanvasRectangle, canvas, x+1, y+1, box.right-1, box.bottom-1);
    int center = (size-1)/2 + !released;
    x += center + (direction > 0 ? 3 : -4);
    y += center;
    if (self[0x2c] & 8) controlPaint::pen(self, canvas, 0x56);
    else raster::state(canvas).ink = *game<Pixel *>(0x594058);
    Pixel pixel{};
    invoke(gameEntry::drawCanvasPixel, canvas, &pixel, x, y);
    for (int i = 1; i <= 3; ++i) {
        raster::state(canvas).penX = x - direction*i;
        raster::state(canvas).penY = y-i;
        invoke(gameEntry::canvasLineTo, canvas, x - direction*i, y+i);
    }
    int shaft = x + (direction > 0 ? -7 : 4);
    invoke(gameEntry::drawCanvasRectangle, canvas, shaft, y-1, shaft+3, y+1);
}

void drawButton(P self, int part, bool released)
{
    using views::invoke;
    auto bounds = at<raster::Region>(self, 0x14);
    P canvas = invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), self);
    int position = at<int>(self, 0x9c);
    if (part == Left && (released || position > at<int>(self, 0x94))) {
        arrow(self, canvas, bounds.left + 1, bounds.top + 1, released, -1);
    } else if (part == Right && (released || position < at<int>(self, 0x98) - at<int>(self, 0xac))) {
        int x = bounds.right - abs(bounds.bottom - bounds.top) + 1;
        arrow(self, canvas, x, bounds.top + 1, released, 1);
    }
}
}

extern "C" P __fastcall InitHorizontalScroll(P self, void *, int x, int y, int w, int h, P parent,
                                              int id, unsigned style)
{
    at<raster::Region>(self, 0x14) = {};
    at<P>(self, 0) = game<P>(0x52a000);
    at<int>(self, 12) = 0;
    views::invoke(0x4bedc8, self, P{}, x, y, w, 13, parent, id, style);
    at<P>(self, 0) = game<P>(0x52ed10);
    if (h) views::invoke(gameEntry::windowSize, self, x + w - 1, y + h - 1, 1);
    for (int i : {0x90, 0x94, 0x98, 0x9c, 0xa0, 0xb4, 0x84}) at<int>(self, i) = 0;
    at<int>(self, 0xa4) = at<int>(self, 0xa8) = -1;
    return self;
}

extern "C" void __fastcall PressHorizontalScroll(P self, void *, int x, int y)
{
    using namespace hscroll;
    if (self[0x2c] & 8) return;
    views::invoke(gameEntry::takeCapture, self, 0);
    int part = views::invoke<int>(0x4ea8b1, self, x, y);
    at<int>(self, 0x90) = part;
    drawButton(self, part, false);
    if (part == Thumb) {
        at<int>(self, 0xa0) = at<int>(self, 0x9c);
        at<int>(self, 0xb0) = x;
    } else if (part == Left || part == Right || part == PageLeft || part == PageRight) {
        gameUI::startTimer(puzzle::manager(), self, 0, {250});
        at<int>(self, 0xb8) = at<int>(self, 0xb4) = 1;
    }
    views::invoke(gameEntry::finishWindowPaint, puzzle::manager());
}

extern "C" void __fastcall ReleaseHorizontalScroll(P self, void *, int x, int y)
{
    using namespace hscroll;
    int &position = at<int>(self, 0x9c);
    int before = position;
    P manager = puzzle::manager();
    if (at<int>(self, 0xb4)) {
        gameUI::stopTimer(manager, self, 0);
        at<int>(self, 0xb4) = 0;
    }
    if (gameView::windows(manager).capture == self) gameUI::dropCapture(self);
    int part = views::invoke<int>(0x4ea8b1, self, x, y);
    drawButton(self, part, true);
    views::invoke(gameEntry::finishWindowPaint, manager);
    int &pressed = at<int>(self, 0x90);
    advance(self, part);
    if (position != before || pressed == Thumb) views::dispatch(self, 0xb4);
    if (position != before) views::dispatch(at<P>(self, 0x30), 0x18, self, 400);
    pressed = None;
}

extern "C" void __fastcall DragHorizontalScroll(P self, void *, int x, int y)
{
    using namespace hscroll;
    int pressed = at<int>(self, 0x90);
    if (!pressed) return;
    int part = views::invoke<int>(0x4ea8b1, self, x, y);
    bool outside = part && part != pressed;
    if (pressed != Thumb) {
        drawButton(self, pressed, outside);
        views::invoke(gameEntry::finishWindowPaint, puzzle::manager());
        return;
    }
    int &value = at<int>(self, 0x9c);
    int before = value;
    controlPaint::Paint paint(self);
    if (outside) {
        value = at<int>(self, 0xa0);
        if (value != before) views::dispatch(self, 0xb4);
    } else {
        auto bounds = at<raster::Region>(self, 0x14);
        Travel travel(bounds);
        if (!travel.length) return;
        int offset = std::max(0, std::min(x-travel.start, travel.length));
        int minimum = at<int>(self, 0x94);
        int range = std::max(0, at<int>(self, 0x98)-at<int>(self, 0xac)-minimum);
        value = minimum + int((static_cast<long long>(range)*offset+travel.length/2)/travel.length);
        views::dispatch(self, 0xb4);
        P canvas = paint.canvas;
        int old = SelectCanvasRaster(canvas, nullptr, 1, -1);
        raster::state(canvas).ink = *game<Pixel *>(0x594008);
        raster::state(canvas).filled = 0;
        int half = bounds.height()/2;
        int center = travel.start+offset;
        views::invoke(gameEntry::drawCanvasRectangle, canvas, center-half-1, bounds.top+1, center+half, bounds.bottom-1);
        SelectCanvasRaster(canvas, nullptr, old, -1);
    }
    if (before != value) views::dispatch(at<P>(self, 0x30), 0x18, self, 400);
}
