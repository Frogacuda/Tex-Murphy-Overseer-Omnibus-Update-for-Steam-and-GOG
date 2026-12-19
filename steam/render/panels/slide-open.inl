namespace panes {
// Slide and repaint use the same native-size slice. The monitor-sized
// transform is applied once by the compositor, never by the panel.
static void paintSlice(P self, P image, int extent, const controlPaint::MovingArt *motion = nullptr, P background = nullptr)
{
    using raster::Region;
    Region screen = at<Region>(at<P>(puzzle::manager(), 4), 0x14);
    Region open = at<Region>(self, 0xd0);
    int w = at<int>(image, 8), h = at<int>(image, 12);
    unsigned edge = self[0x8c];
    extent = std::min(extent, (edge & 3) ? w : h);
    if (extent <= 0 && !background) return;
    Region src{0, 0, w - 1, h - 1};
    int x = open.left, y = open.top;
    if (edge & 1) {
        x = screen.right + 1 - extent;
        src.right = extent - 1;
    } else if (edge & 2) {
        x = screen.left;
        src.left = w - extent;
    } else if (edge & 4) {
        y = screen.top;
        src.top = h - extent;
    } else {
        y = screen.bottom + 1 - extent;
        src.bottom = extent - 1;
    }
    controlPaint::Paint paint(self);
    game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(paint.canvas);
    if (background) {
        CopyCanvasRegion(paint.canvas, nullptr, open.left, open.top, background,
                         {0, 0, open.right-open.left, open.bottom-open.top});
        if (extent <= 0) return;
    }
    if (motion && motion->show(paint.canvas, x, y, src)) return;
    CopyCanvasRegion(paint.canvas, nullptr, x, y, image, src);
}
}

extern "C" void __fastcall SlidePaneOpen(P self, void *, int animate)
{
    using views::invoke;
    using raster::Region;
    panes::move(self, 0xd0);
    auto open = at<Region>(self, 0xd0);
    P &background = at<P>(self, 0x10);
    if (!at<int>(self, 4) && !background && at<int>(self, 12)) {
        controlPaint::Paint paint(nullptr);
        background = invoke<P>(gameEntry::extractCanvasRegion, paint.canvas, open);
    }
    P image = at<P>(self, 0x88);
    if (!image) return;
    unsigned edge = self[0x8c];
    int length = at<int>(image, (edge & 3) ? 8 : 12);
    int steps = at<int>(self, 0xe0);
    if (animate && steps > 0) {
        controlPaint::MovingArt motion(image, steps > 1);
        int visible = at<int>(self, 0x94) ? at<int>(self, 0x9c) : 0;
        int increment = (at<int>(at<P>(self, 0x84), (edge & 3) ? 8 : 12) << 8) / steps;
        for (int step = 1; step <= steps; ++step) {
            DWORD deadline = PanelClock() + 10;
            int extent = (step * increment) >> 8;
            if (step == steps) {
                motion.clear();
                panes::paintSlice(self, image, length);
            } else {
                if (extent <= visible) continue;
                panes::paintSlice(self, image, extent, &motion);
            }
            PanelWait(deadline);
        }
    } else {
        panes::paintSlice(self, image, length);
    }
    at<int>(self, 4) = at<int>(self, 8) = 1;
}
