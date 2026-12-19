extern "C" void __fastcall RepeatHorizontalScroll(P self, void *, int)
{
    using namespace hscroll;
    using views::invoke;
    P manager = puzzle::manager();
    int before = at<int>(self, 0x9c);
    if (at<int>(self, 0xb8)) {
        invoke(gameEntry::killTimer, manager, 0, self);
        at<int>(self, 0xb8) = 0;
        invoke(0x4c80db, manager, 100, 0, self);
    }
    POINT point{};
    if (!GetPoint(&point)) return;
    int part = invoke<int>(0x4ea8b1, self, point.x, point.y);
    if (part != at<int>(self, 0x90)) return;
    advance(self, part);
    if (at<int>(self, 0x9c) != before) views::dispatch(self, 0xb4);
    if (part == Left || part == Right) {
        drawButton(self, part, false);
        invoke(gameEntry::finishWindowPaint, manager);
    }
    if (at<int>(self, 0x9c) != before)
        views::dispatch(at<P>(self, 0x30), 0x18, self, 400);
}

extern "C" void __fastcall PaintHorizontalScroll(P self, void *)
{
    using views::invoke;
    using raster::Region;
    if (!invoke<int>(gameEntry::isVisible, self)) return;
    P manager = puzzle::manager();
    Region bounds = at<Region>(self, 0x14);
    controlPaint::Paint paint(self);
    P canvas = paint.canvas;
    int width = abs(bounds.right - bounds.left) + 1;
    int height = abs(bounds.bottom - bounds.top) + 1;
    int &left = at<int>(self, 0xa4), &right = at<int>(self, 0xa8);
    hscroll::Travel travel(bounds);
    if (travel.length) {
        int minimum = at<int>(self, 0x94);
        int range = at<int>(self, 0x98) - at<int>(self, 0xac) - minimum;
        int center = 0;
        if (range > 0)
            center = travel.start + int((static_cast<long long>(at<int>(self, 0x9c)-minimum) *
                                         travel.length + range/2) / range);
        left = center - height / 2 - 1;
        right = left + height - 1;
    } else {
        left = right = -1;
    }
    bool focused = at<P>(manager, 8) == self && !(self[0x2c] & 8);
    invoke(focused ? gameEntry::raiseBorder : gameEntry::lowerBorder, self, canvas, bounds);
    hscroll::arrow(self, canvas, bounds.left + 1, bounds.top + 1, true, -1);
    hscroll::arrow(self, canvas, bounds.right - height + 2, bounds.top + 1, true, 1);
    Region track{bounds.left + height - 1, bounds.top + 1, bounds.right - height + 1, bounds.bottom - 1};
    if (self[0x2d] & 2) {
        controlPaint::DrawItem request{self, canvas, track, 0x84, at<int>(self, 0x24),
                                       at<int>(self, 0x9c), 0, 0};
        views::dispatch(at<P>(self, 0x30), 0x80, &request);
    } else {
        Pixel color{};
        views::dispatch<Pixel *>(canvas, 0x2c, &color, at<unsigned>(self, 0x50) & 0xffffff);
        at<int>(canvas, 0x58) = 1;
        invoke(gameEntry::drawCanvasRectangle, canvas, track);
        track.left = left;
        track.right = right;
        invoke(gameEntry::raiseBorder, self, canvas, track);
        auto &flags = at<unsigned short>(canvas, 0x5e);
        flags |= 8;
        invoke(gameEntry::selectCanvasRaster, canvas, (flags >> 4) & 15, -1);
        if (P thumb = at<P>(self, 0x84)) {
            int x = left + (abs(right - left) + 1) / 2 - at<int>(self, 0x8c) / 2;
            int y = track.top + (abs(track.bottom - track.top) + 1) / 2 - at<int>(self, 0x88) / 2;
            BlitCanvas(canvas, nullptr, x, y, thumb);
        }
    }
}

static void loadScrollThumb(P self, int resource, bool vertical)
{
    using views::invoke;
    using raster::Region;
    alignas(4) unsigned char image[48] = {};
    invoke(0x4dafc2, image, resource);
    P screen = at<P>(puzzle::manager(), 0x1c);
    P source = invoke<P>(gameEntry::tgaCanvas, image, 1, at<int>(screen, 16));
    if (source) {
        int width = at<int>(source, 8);
        P thumb = raster::artwork(screen, source, true);
        at<P>(self, vertical ? 0x90 : 0x84) = thumb;
        if (thumb) {
            if (vertical) {
                at<int>(self, 0xb8) = at<int>(self, 0xb4) = width;
                at<unsigned>(self, 0xe5) |= 1;
            } else {
                at<int>(self, 0x8c) = at<int>(self, 0x88) = width;
            }
            views::dispatch(self, 0xb4);
        }
    }
    invoke(gameEntry::destroyTga, image);
}

extern "C" void __fastcall LoadHorizontalThumb(P self, void *, int resource)
{
    loadScrollThumb(self, resource, false);
}
