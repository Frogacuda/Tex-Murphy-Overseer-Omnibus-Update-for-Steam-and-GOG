extern "C" P __fastcall InitStripButton(P self, void *, P parent, int id, int x, int y,
                                         P name, int frames, P pairs)
{
    using views::invoke;
    std::memset(self + 0x14, 0, 16);
    at<P>(self, 0) = game<P>(0x52a000);
    at<P>(self, 12) = nullptr;
    invoke(0x4bec1f, self, x + at<int>(parent, 0x14), y + at<int>(parent, 0x18),
           -1, -1, parent, id, 0);
    at<P>(self, 0) = game<P>(0x52d760);
    at<int>(self, 0x84) = 0;
    at<int>(self, 0x94) = x;
    at<int>(self, 0x98) = y;
    at<int>(self, 0x9c) = frames;
    at<P>(self, 0x90) = at<P>(self, 0xa1) = nullptr;
    P strip = game<P(__cdecl *)(P, P)>(gameEntry::loadPanelArt)(nullptr, name);
    at<P>(self, 0x8c) = strip;
    if (!strip || frames <= 0) return self;
    invoke(gameEntry::windowSize, self, at<int>(self, 0x14) + at<int>(strip, 8) - 1,
           at<int>(self, 0x18) + at<int>(strip, 12) / frames - 1, 1);
    at<int>(self, 0x88) = 0;
    if (pairs)
        if (P copy = views::allocate(0x50)) at<P>(self, 0xa1) = invoke<P>(0x447050, copy, pairs);
    self[0xa0] = 0;
    at<int>(self, 0x84) = 1;
    self[0x2c] |= 0x80;
    return self;
}

namespace stripButtons
{
static void draw(P self, unsigned char state, P canvas, int x, int y, bool onScreen)
{
    game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(canvas);
    auto bounds = at<raster::Region>(self, 0x14);
    raster::Region area{0, 0, std::abs(bounds.right - bounds.left), std::abs(bounds.bottom - bounds.top)};
    P image = at<P>(self, 0x8c);
    if (state == 2) {
        if (P backing = at<P>(self, 0x90)) {
            image = backing;
            if (onScreen) {
                P parent = at<P>(self, 0x30);
                area = bounds;
                area.left -= at<int>(parent, 0x14);
                area.right -= at<int>(parent, 0x14);
                area.top -= at<int>(parent, 0x18);
                area.bottom -= at<int>(parent, 0x18);
            }
        } else {
            if (!image || at<int>(self, 0x9c) <= 1) return;
            area.top = at<int>(image, 12) - area.height();
            area.bottom += area.top;
        }
    } else if (state != 4) return;
    CopyCanvasRegion(canvas, nullptr, x, y, image, area);
}
}

extern "C" void __fastcall RenderStripButton(P self, void *, unsigned char state, P canvas, int x, int y)
{
    stripButtons::draw(self, state, canvas, x, y, false);
}

extern "C" void __fastcall ShowStripButton(P self, void *, unsigned char state)
{
    controlPaint::Paint paint(self);
    P canvas = paint.canvas;
    stripButtons::draw(self, state, canvas, at<int>(self, 0x14), at<int>(self, 0x18), true);
    if (*game<int *>(0x53c7b8)) game<void(__cdecl *)()>(0x43fc0d)();
}

extern "C" void __fastcall DrawStripButton(P self, void *, unsigned char state)
{
    if (self[0x2d] & 2) {
        state = controlPaint::drawButton(self, state);
    } else ShowStripButton(self, nullptr, state);
    at<int>(self, 0x88) = state & 4;
}
