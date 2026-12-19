extern "C" void __fastcall RepaintDockPane(P self, void *, int redraw)
{
    using raster::Region;
    if (!redraw || (self[0x2c] & 2)) return;
    int state = panes::state(self);
    bool preview = state == panes::Preview;
    bool docked = state == panes::Docked || (preview && at<int>(self, 0x94));
    bool expanded = state >= panes::Open && state <= panes::Leaving;
    if (!expanded && !preview && !docked) return;

    P image = at<P>(self, 0x88);
    if (!image) return;
    unsigned edge = self[0x8c];
    if (expanded) {
        panes::paintSlice(self, image, at<int>(image, (edge & 3) ? 8 : 12));
    } else {
        controlPaint::Paint paint(self);
        P canvas = paint.canvas;
        game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(canvas);
        Region open = at<Region>(self, 0xd0);
        Region source = at<Region>(image, 0x20);
        Region dest = at<Region>(self, 0x14);
        int extent = docked ? at<int>(self, 0x9c) : 6;
        if (edge & 2) {
            source.left = abs(source.right - source.left) + 1 - extent;
            dest = docked ? open : at<Region>(self, 0xb0);
        } else if (edge & 1) {
            source.right = extent;
        } else if (edge & 4) {
            source.top = abs(source.bottom - source.top) + 1 - extent;
            dest = docked ? open : at<Region>(self, 0xb0);
        } else {
            source.bottom = extent;
        }
        CopyCanvasRegion(canvas, nullptr, dest.left, dest.top, image, source);
    }
    at<int>(self, 4) = at<int>(self, 8) = 1;
    // Only a peek at an undocked panel suppresses child painting.
    if (preview && !docked) return;
    for (P child = at<P>(self, 0x34); child; child = at<P>(child, 0x3c))
        views::dispatch(child, 0x74, redraw);
}

extern "C" void __fastcall PositionDockPane(P self, void *, int extent)
{
    using raster::Region;
    at<int>(self,0x9c) = extent;
    auto &r = at<Region>(self,0xc0);
    r = at<Region>(self,0xd0);
    P image = at<P>(self,0x84);
    unsigned edge = self[0x8c];
    if (edge & 4) {
        r.bottom = r.top+extent;
        r.top = r.bottom-at<int>(image,12);
    } else if (edge & 2) {
        r.right = r.left+extent;
        r.left = r.right-at<int>(image,8);
    } else if (edge & 1) {
        r.left = r.right-extent+1;
        r.right = r.left+at<int>(image,8)-1;
    } else {
        r.top = r.bottom-extent;
        r.bottom = r.top+at<int>(image,12);
    }
}
