namespace checkPaint {
using views::invoke;
using controlPaint::pen;

void frame(P self, P canvas, int x, int y, int size, bool focused, bool checked, bool pressed)
{
    invoke(gameEntry::selectCanvasRaster, canvas, 0, -1);
    pen(self, canvas, 0x50);
    raster::state(canvas).filled = 1;
    invoke(gameEntry::drawCanvasRectangle, canvas, x, y, x + size - 1, y + size - 1);
    auto edge = [&](int color, int dx, int dy) {
        if (focused) raster::state(canvas).ink = *game<unsigned *>(0x594058);
        else pen(self, canvas, color);
        raster::state(canvas).penX = x;
        raster::state(canvas).penY = y + size;
        invoke(gameEntry::canvasLineTo, canvas, x + dx, y + dy);
        invoke(gameEntry::canvasLineTo, canvas, x + size, y);
    };
    bool inset = checked || pressed;
    edge(inset ? 0x56 : 0x53, 0, 0);
    edge(inset ? 0x53 : 0x56, size, size);
    auto light = *game<unsigned *>(0x59403f) & 0xffffff;
    auto dark = *game<unsigned *>(0x594042) & 0xffffff;
    invoke(0x4a5dba, canvas, x + 1, y + 1, x + size - 1, y + size - 1,
           checked ? dark : light, checked ? light : dark, 4);
    if (checked) {
        actionIcons::rgb(canvas, 1, 1, 1);
        raster::state(canvas).filled = 1;
        int margin = size / 3;
        invoke(gameEntry::drawCanvasRectangle, canvas, x + margin, y + margin, x + size - margin, y + size - margin);
    } else {
        pen(self, canvas, pressed ? 0x50 : 0x56);
        if (self[0x2c] & 8) {
            pen(self, canvas, 0x6e);
            if (!pressed) invoke(gameEntry::drawCanvasRectangle, canvas, x + 3, y + 3, x + size - 3, y + size - 3);
        }
    }
}
}

extern "C" void __fastcall PaintCheckbox(P self, void *)
{
    using views::invoke;
    if (!gameUI::isVisible(self)) return;
    P manager = puzzle::manager();
    auto box = at<raster::Region>(self, 0x14);
    bool disabled = (self[0x2c] & 8) != 0;
    bool focus = gameView::windows(manager).focus == self;
    if (self[0x2d] & 2) {
        controlPaint::DrawItem draw{self, nullptr, box, 0x86, at<int>(self, 0x24), 0,
                                   (disabled ? 4 : 0) | (focus ? 16 : 0), 0};
        views::dispatch(at<P>(self, 0x30), 0x80, &draw);
        return;
    }
    focus = focus && !disabled;
    bool pressed = at<int>(self, 0x8c) != 0;
    bool checked = at<int>(self, 0x84) != 0;
    if (pressed && at<int>(self, 0x88)) checked = !checked;
    controlPaint::Paint paint(self);
    P canvas = paint.canvas;
    int size = at<P>(raster::state(canvas).smoothFont, 0)[9] - 1;
    if (at<P>(self, 0x10) && at<int>(self, 12) && at<int>(self, 8))
        BlitCanvas(canvas, nullptr, box.left, box.top, at<P>(self, 0x10));
    if (P strip = at<P>(self, 0x90)) {
        int index = (focus ? 4 : 0) | (pressed ? 2 : 0) | int(checked);
        int side = at<int>(strip, 12);
        int pad = box.bottom - box.top > side ? (box.bottom - box.top - side) / 2 : 0;
        actionIcons::rgb(canvas, 255, 0, 255);
        controlPaint::enableTransparency(canvas);
        raster::state(canvas).key = raster::state(canvas).ink;
        CopyCanvasRegion(canvas, nullptr, box.left + pad, box.top + pad, strip,
                         {index * side, 0, (index + 1) * side - 1, side});
    } else {
        checkPaint::frame(self, canvas, box.left, box.top, size, focus, checked, pressed);
    }
    P label = at<P>(self, 0x28);
    if (label && *label) {
        canvas[0x5e] &= 0xf7;
        invoke(gameEntry::selectCanvasRaster, canvas, canvas[0x5e] >> 4, -1);
        auto text = [&](int offset, int color) {
            controlPaint::pen(self, canvas, color);
            raster::state(canvas).penX = box.left + *game<int *>(0x55ea9c) / 4 + size + offset;
            raster::state(canvas).penY = box.top + 2 + offset;
            invoke(gameEntry::drawText, canvas, label, 1);
        };
        if (invoke<int>(0x4c82c6, manager, 1)) text(1, 0x62);
        text(0, focus ? 0x7d : disabled ? 0x6b : 0x59);
    }
}
