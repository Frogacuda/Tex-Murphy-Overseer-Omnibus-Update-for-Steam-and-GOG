namespace controlPaint {
static void buttonCaption(P self, P canvas, Region box, P label, bool pressed, bool focused)
{
    P font = raster::state(canvas).smoothFont;
    if (!font) return;
    enableTransparency(canvas);
    int width = invoke<int>(0x4b443b, font, label);
    int x = box.left + box.width() / 2 - width / 2;
    int y = box.top + box.height() / 2 - at<P>(font, 0)[9] / 2;
    if (self[0x2c] & 16) x = box.left + 3;
    if (self[0x2d] & 64) x = box.right - width - 5;
    x += pressed;
    y += pressed;
    if (invoke<int>(0x4c82c6, puzzle::manager(), 1)) {
        pen(self, canvas, 0x62);
        position(canvas, x + 1, y + 1);
        invoke(gameEntry::drawText, canvas, label, 1);
    }
    bool disabled = (self[0x2c] & 8) != 0;
    if (pressed || (focused && !disabled)) pen(game<P>(0x594018), canvas, 0x2d);
    else pen(self, canvas, disabled ? 0x6b : 0x59);
    position(canvas, x, y);
    invoke(gameEntry::drawText, canvas, label, 1);
}

static void buttonImage(P self, P canvas, Region box, P normal, bool pressed)
{
    auto &flags = raster::state(canvas).flags;
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    if (self[0x92] & 32) {
        enableTransparency(canvas);
        raster::state(canvas).key = *game<Pixel *>(0x594054);
    } else {
        flags &= ~8;
        SelectCanvasRaster(canvas, nullptr, flags >> 4, -1);
    }
    int x = box.left + box.width() / 2 - at<int>(normal, 8) / 2;
    int y = box.top + box.height() / 2 - at<int>(normal, 12) / 2;
    if (!pressed || (self[0x92] & 16)) BlitCanvas(canvas, nullptr, x, y, normal);
    if (pressed) {
        if (P down = at<P>(self, 0x88)) BlitCanvas(canvas, nullptr, box.left, box.top, down);
        else BlitCanvas(canvas, nullptr, x + 1, y + 1, normal);
    }
    flags &= ~8;
    SelectCanvasRaster(canvas, nullptr, flags >> 4, -1);
}

static void raisedEdges(P self, P canvas, Region &box, bool pressed, bool focused)
{
    auto upper = [&](int inset) {
        position(canvas, box.left + inset, box.bottom - inset);
        CanvasLineTo(canvas, nullptr, box.left + inset, box.top + inset);
        CanvasLineTo(canvas, nullptr, box.right - inset, box.top + inset);
    };
    if (pressed) {
        pen(self, canvas, 0x50);
        upper(2);
    }
    actionIcons::rgb(canvas, 1, 1, 1);
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    raster::state(canvas).filled = 0;
    outlineBox(canvas, box);
    if (focused || at<int>(self, 0xc0)) {
        ++box.left;
        ++box.top;
        --box.right;
        --box.bottom;
        outlineBox(canvas, box);
    }
    pen(self, canvas, pressed ? 0x56 : 0x53);
    upper(1);
    pen(self, canvas, pressed ? 0x53 : 0x56);
    position(canvas, box.right - 1, box.top + 1);
    CanvasLineTo(canvas, nullptr, box.right - 1, box.bottom - 1);
    CanvasLineTo(canvas, nullptr, box.left + 2, box.bottom - 1);
}
}

extern "C" void __fastcall PaintStandardButton(P self, void *, unsigned char action)
{
    using namespace controlPaint;
    if (!gameUI::isVisible(self) || (self[0x2c] & 2)) return;
    Paint paint(self);
    P canvas = paint.canvas;
    Region box = at<Region>(self, 0x14);
    bool pressed = (action & 4) != 0;
    bool focused = gameView::windows().focus == self;
    bool framed = !(self[0x92] & 16);
    bool artworkOnly = (self[0x92] & 2) != 0;
    P &cached = at<P>(self, 0x97);
    if (self[0x93] && cached && !pressed) {
        SelectCanvasRaster(canvas, nullptr, 0, -1);
        BlitCanvas(canvas, nullptr, box.left, box.top, cached);
        return;
    }
    if (framed) {
        SelectCanvasRaster(canvas, nullptr, 0, -1);
        raster::state(canvas).filled = 1;
        if (!artworkOnly) buttonGradient(canvas, box);
    }
    if (P normal = at<P>(self, 0x84)) buttonImage(self, canvas, box, normal, pressed);
    else if (P label = at<P>(self, 0x28)) buttonCaption(self, canvas, box, label, pressed, focused);
    if (artworkOnly) return;
    if (framed) raisedEdges(self, canvas, box, pressed, focused);
    if (self[0x93] && !cached && !pressed) {
        cached = dispatch<P>(canvas, 0x1c, box.width(), box.height());
        if (!cached) return;
        SelectCanvasRaster(cached, nullptr, 0, -1);
        CopyCanvasRegion(cached, nullptr, 0, 0, canvas, box);
    }
}
