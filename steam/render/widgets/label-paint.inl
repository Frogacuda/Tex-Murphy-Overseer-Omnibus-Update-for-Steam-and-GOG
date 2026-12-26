namespace controlPaint {
void position(P canvas, int x, int y)
{
    raster::state(canvas).penX = x;
    raster::state(canvas).penY = y;
}
}

extern "C" void __fastcall PaintStaticLabel(P self, void *)
{
    using views::invoke;
    using namespace controlPaint;
    if (!gameUI::isVisible(self) || (self[0x2c] & 2)) return;
    auto box = at<raster::Region>(self, 0x14);
    bool disabled = self[0x2c] & 8;
    if (self[0x2d] & 2) {
        DrawItem draw{self, nullptr, box, 0x82, at<int>(self, 0x24), 0, disabled ? 4 : 0, 0};
        views::dispatch(at<P>(self, 0x30), 0x80, &draw);
        return;
    }
    controlPaint::Paint paint(self);
    P canvas = paint.canvas;
    if (at<P>(self, 0x10) && at<int>(self, 12) && at<int>(self, 8))
        BlitCanvas(canvas, nullptr, box.left, box.top, at<P>(self, 0x10));
    enableTransparency(canvas);
    int y = box.top;
    P text = at<P>(self, 0x28);
    while (text && y <= box.bottom && !disabled) {
        unsigned char line[256]{};
        P next = invoke<P>(0x4ea0ed, self, text, line, box.width(), canvas);
        if (!line[0]) break;
        P font = raster::state(canvas).smoothFont;
        int width = invoke<int>(0x4b443b, font, line);
        int x = box.left + box.width() / 2 - width / 2 + 1;
        if (self[0x2c] & 0x10) x = box.left;
        if (self[0x2d] & 0x40) x = box.right - width - 1;
        pen(self, canvas, 0x53);
        position(canvas, x, y);
        pen(self, canvas, 0x59);
        position(canvas, x, y);
        invoke(gameEntry::drawText, canvas, line, at<int>(self, 0x84));
        y += at<P>(font, 0)[9] + 1;
        if (next == text) break;
        text = next;
    }
}

extern "C" void __fastcall PaintGroupFrame(P self, void *)
{
    using views::invoke;
    using namespace controlPaint;
    auto box = at<raster::Region>(self, 0x14);
    int top = box.top;
    controlPaint::Paint paint(self);
    P canvas = paint.canvas;
    bool captioned = self[0x2e] & 2;
    if (captioned) box.top += at<P>(raster::state(canvas).smoothFont, 0)[9] * 2 / 3;
    invoke(gameEntry::selectCanvasRaster, canvas, 0, -1);
    if (!captioned) invoke(gameEntry::lowerBorder, self, canvas, box);
    if (self[0x2e] & 1)
        invoke(gameEntry::raiseBorder, self, canvas, box.left + 1, box.top + 1, box.right - 1, box.bottom - 1);
    P label = at<P>(self, 0x28);
    if (captioned && label) {
        int x = box.left + 5;
        pen(self, canvas, 0x56);
        position(canvas, box.right, box.top);
        int width = invoke<int>(0x4b443b, raster::state(canvas).smoothFont, label);
        invoke(gameEntry::canvasLineTo, canvas, x + width, box.top);
        position(canvas, x, box.top);
        invoke(gameEntry::canvasLineTo, canvas, box.left, box.top);
        invoke(gameEntry::canvasLineTo, canvas, box.left, box.bottom);
        pen(self, canvas, 0x53);
        position(canvas, box.right, box.top);
        invoke(gameEntry::canvasLineTo, canvas, box.right, box.bottom);
        invoke(gameEntry::canvasLineTo, canvas, box.left, box.bottom);
        enableTransparency(canvas);
        pen(self, canvas, 0x53);
        position(canvas, x, top);
        if (invoke<int>(0x4c82c6, puzzle::manager(), 1)) {
            pen(self, canvas, 0x62);
            position(canvas, x + 2, top + 2);
            invoke(gameEntry::drawText, canvas, label, 1);
        }
        pen(self, canvas, 0x59);
        position(canvas, x + 1, top + 1);
        invoke(gameEntry::drawText, canvas, label, 1);
    }
}

extern "C" char *__fastcall WrapControlLine(P, void *, char *text, char *out, int width, P canvas)
{
    int space = -1;
    *out = 0;
    for (int i = 0; text[i]; ++i) {
        if (text[i] == ' ') space = i;
        out[i] = text[i];
        out[i+1] = 0;
        if (views::invoke<int>(0x4b443b, raster::state(canvas).smoothFont, out) <= width) continue;
        if (space < 0) {
            out[i] = 0;
            return i ? text+i : nullptr;
        }
        out[space+1] = 0;
        if (space == i) while (text[space] == ' ') ++space;
        else ++space;
        return text+space;
    }
    return nullptr;
}
