namespace puzzleMeter {
using raster::Region;
using views::invoke;
using views::dispatch;
using controlPaint::enableTransparency;

static void ink(P canvas, int red, int green, int blue)
{
    Pixel pixel{};
    dispatch(canvas, 0x28, &pixel, red, green, blue);
}

static void opaque(P canvas)
{
    canvas[0x5e] &= ~8;
    SelectCanvasRaster(canvas, nullptr, canvas[0x5e] >> 4, -1);
}

static void rectangle(P canvas, Region box, bool filled = true)
{
    raster::state(canvas).filled = filled;
    DrawCanvasRectangle(canvas, nullptr, box.left, box.top, box.right, box.bottom);
}

static void drawLabel(P canvas, int x, int y, const char *text)
{
    controlPaint::position(canvas, x, y);
    invoke(gameEntry::drawText, canvas, text, 0);
}

static int measure(P font, const char *text)
{
    return invoke<int>(gameEntry::smoothTextWidth, font, text);
}

static void loadLabel(int id, char (&text)[81])
{
    gameUI::getString(gameAbi::slot(gameSlot::resources), id, text, 80);
}

static void presentArea(P self, Region box, bool solid = false)
{
    controlPaint::Paint paint(nullptr);
    if (solid) opaque(paint.canvas);
    CopyCanvasRegion(paint.canvas, nullptr, at<int>(self, 0x14) + box.left,
        at<int>(self, 0x18) + box.top, at<P>(self, 0x105), box);
    if (solid) enableTransparency(paint.canvas);
}
}

extern "C" void __fastcall PaintPuzzleScore(P self, void *, int refresh)
{
    using namespace puzzleMeter;
    if (self[0x1fa]) return;
    int score = at<int>(at<P>(self, 0x333), 16);
    int &last = at<int>(self, 0x1d5);
    if (last == score) return;

    int left = at<int>(self, 0x1e1);
    Region box{left, 350, left + 30, 370};
    P canvas = at<P>(self, 0x105);
    opaque(canvas);
    ink(canvas, 0, 0, 0);
    rectangle(canvas, box);
    enableTransparency(canvas);

    char text[16]{};
    _itoa_s(score, text, 10);
    P font = at<P>(self, 0x12d);
    raster::state(canvas).smoothFont = font;
    ink(canvas, 160, 0, 0);
    drawLabel(canvas, box.right + 1 - measure(font, text), box.top, text);
    if (refresh) presentArea(self, box);
    last = score;
}

extern "C" void __fastcall PaintPuzzleMeter(P self, void *, int refresh)
{
    using namespace puzzleMeter;
    if (self[0x1fa]) return;
    int value = std::max(0, at<int>(at<P>(self, 0x333), 0x18));
    int &last = at<int>(self, 0x1d9);
    if (last == value) return;

    P canvas = at<P>(self, 0x105);
    int left = at<int>(self, 0x1e5);
    int &previous = at<int>(self, 0x1dd);
    opaque(canvas);
    // A reset paints the full bar. Each tick erases only the depleted span.
    if (last == -1) {
        ink(canvas, 160, 0, 0);
        rectangle(canvas, {left, 320, 639, 339});
        previous = 639;
    }
    int edge = left + (640 - left) * value / 50 - 1;
    if (previous > edge) {
        Region depleted{edge, 320, previous, 339};
        ink(canvas, 0, 0, 0);
        rectangle(canvas, depleted);
        if (refresh) presentArea(self, depleted);
    }
    enableTransparency(canvas);
    last = value;
    previous = edge;
}

extern "C" void __fastcall PaintPuzzleCaption(P self, void *, P canvas)
{
    using namespace puzzleMeter;
    P child = gameUI::dialogItem(self, 1);
    auto text = dispatch<const char *>(child, 0xcc);
    P font = at<P>(self, 0x129);
    Region box = at<Region>(child, 0x14);
    int x = box.left - at<int>(self, 0x14) + (abs(box.right - box.left) + 1 - measure(font, text)) / 2;
    int y = box.top - at<int>(self, 0x18) + (abs(box.bottom - box.top) + 1 - at<P>(font, 0)[9]) / 2;
    raster::state(canvas).smoothFont = font;
    ink(canvas, 200, 200, 200);
    drawLabel(canvas, x, y, text);
}

extern "C" void __fastcall ShowPuzzleNotice(P self, void *)
{
    using namespace puzzleMeter;
    self[0x1f9] = 1;
    invoke(0x493d3e, self);
    memset(self + 0x207, 0, 300);
    char text[81]{};
    loadLabel(69, text);
    P font = at<P>(self, 0x12d);
    int half = measure(font, text) / 2;
    Region box{280 - half, 145, 360 + half, 195};
    P canvas = at<P>(self, 0x105);
    ink(canvas, 224, 224, 224);
    rectangle(canvas, box);
    ink(canvas, 0, 0, 0);
    rectangle(canvas, {box.left + 10, 155, box.right - 10, 185}, false);
    at<int>(at<P>(self, 0x101), 0x58) = 1;
    raster::state(canvas).smoothFont = font;
    opaque(canvas);
    drawLabel(canvas, 320 - half, 160, text);
    enableTransparency(canvas);
    presentArea(self, box, true);
}

extern "C" void __fastcall PaintPuzzleLabels(P self, void *, P canvas)
{
    using namespace puzzleMeter;
    P font = at<P>(self, 0x12d);
    raster::state(canvas).smoothFont = font;
    char text[81]{};
    loadLabel(67, text);
    at<int>(self, 0x1e5) = measure(font, text) + 10;
    ink(canvas, 160, 0, 0);
    drawLabel(canvas, 0, 320, text);
    loadLabel(68, text);
    at<int>(self, 0x1e1) = measure(font, text) + 10;
    drawLabel(canvas, 0, 350, text);
}
