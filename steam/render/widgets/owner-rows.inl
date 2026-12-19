namespace controlPaint {
static void solidRow(P canvas, const Region &box, bool filled = true)
{
    at<int>(canvas, 0x58) = filled;
    DrawCanvasRectangle(canvas, nullptr, box.left, box.top, box.right, box.bottom);
}

static void itemText(P list, int index, TextScope &text, int x, int y)
{
    // The records have different fixed lengths. Leave a terminator even
    // for a full 512-byte alphabet entry.
    char label[513]{};
    invoke<int>(0x4e53ad, list, index, label);
    text.draw(x, y, label);
}

static void drawListButton(const DrawItem &item)
{
    if (!invoke<int>(gameEntry::isVisible, item.control)) return;
    P strip = game<P(__cdecl *)(P, P)>(gameEntry::loadPanelArt)(nullptr, *game<P *>(0x540ebc));
    if (!strip) return;
    {
        Paint paint(item.control);
        game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(paint.canvas);
        int height = at<int>(strip, 12), middle = height / 2;
        bool pressed = (item.data & 4) != 0;
        Region source{0, pressed ? middle + 1 : 0, at<int>(strip, 8), pressed ? height : middle};
        CopyCanvasRegion(paint.canvas, nullptr, item.bounds.left, item.bounds.top, strip, source);
    }
    dispatch(strip, 0x20, 1);
}
}

extern "C" void __fastcall PaintFramedListRow(P self, void *, controlPaint::DrawItem *item)
{
    using namespace controlPaint;
    const int x = at<int>(self, 0x14), y = at<int>(self, 0x18);
    const Region &screen = item->bounds;
    Region box{screen.left-x, screen.top-y, screen.right-x, screen.bottom-y};
    P canvas = at<P>(self, 0x101);
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    int gray = (item->flags & 1) ? 255 : 0;
    actionIcons::rgb(canvas, gray, gray, gray);
    solidRow(canvas, box, false);
    actionIcons::rgb(canvas, 0, 0, 0);
    solidRow(canvas, {box.left+1, box.top+1, box.right-1, box.bottom-1});
    actionIcons::rgb(canvas, 0, 192, 0);
    TextScope text(canvas);
    itemText(item->control, item->index, text, box.left+4, box.top+2);

    Paint paint(nullptr);
    // Only select the key here. The enclosing panel owns the raster mode.
    at<Pixel>(paint.canvas, 0xd4) = actionIcons::rgb(paint.canvas, 252, 0, 252);
    CopyCanvasRegion(paint.canvas, nullptr, screen.left, screen.top, canvas, box);
}

extern "C" void __fastcall PaintListEvent(P self, void *, controlPaint::DrawItem *item)
{
    using namespace controlPaint;
    if (item->id == 0x7f7) return drawListButton(*item);
    if (item->id != 0x7f4) return;
    P canvas = item->canvas, list = at<P>(self, 0x101);
    Pixel previous = at<Pixel>(canvas, 0x90);
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    pen(list, canvas, (item->flags & 1) ? 0x71 : 0x50);
    solidRow(canvas, item->bounds);
    int gray = item->data == 1 ? 31 : 0;
    actionIcons::rgb(canvas, gray, gray, item->data == 2 ? 127 : gray);
    TextScope text(canvas);
    text.font = *game<P *>(0x53e860);
    itemText(list, item->index, text, item->bounds.left, item->bounds.top);
    at<Pixel>(canvas, 0x90) = previous;
}

extern "C" void __fastcall PaintAlphabetRow(P self, void *, controlPaint::DrawItem *item)
{
    using namespace controlPaint;
    if (!at<P>(self, 0)) return;
    P canvas = item->canvas;
    pen(item->control, canvas, 0x50);
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    solidRow(canvas, item->bounds);
    Pixel color{};
    at<Pixel>(canvas, 0x90) = *invoke<Pixel *>(0x46b253, gameAbi::slot(gameSlot::chapter), &color, item->data);
    TextScope text(canvas);
    text.font = *game<P *>(0x53e860);
    itemText(at<P>(self, 0xa0), item->index, text, item->bounds.left+2, item->bounds.top);
}

extern "C" void __fastcall PaintOwnerCaption(P self, void *, controlPaint::DrawItem *item)
{
    using namespace controlPaint;
    P screen = at<P>(puzzle::manager(), 0x1c);
    Pixel previous = at<Pixel>(screen, 0xd4);
    at<Pixel>(screen, 0xd4) = actionIcons::rgb(screen, 0, 0, 0);
    enableTransparency(screen);
    switch (item->id) {
    case 0x7fc:
        invoke(0x422d37, self);
        break;
    case 0x801:
        if (int id = at<int>(self, 0x51c)) {
            Paint paint(nullptr);
            char buffer[26]{};
            auto label = invoke<char *>(gameEntry::getString, gameAbi::slot(gameSlot::resources), id, buffer, 25);
            at<P>(paint.canvas, 0x64) = at<P>(self, 0x196);
            pen(self, paint.canvas, 0x520);
            invoke(gameEntry::copyBitmapText, paint.canvas, at<int>(item->control, 0x14), at<int>(item->control, 0x18), label);
        }
        break;
    case 0x82c:
        if (int id = at<int>(self, 0x527))
            invoke(0x440d3b, self, item->control, id, at<P>(self, 0x196), self+0x52b, 1);
        break;
    }
    at<Pixel>(screen, 0xd4) = previous;
}

extern "C" void __fastcall PaintNameLabel(P self, void *)
{
    using namespace controlPaint;
    char label[41]{};
    invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), 70, label, 40);
    P font = at<P>(self, 0x196);
    auto &box = at<Region>(self, 0xca0);
    box = {110, 97, 110 + invoke<int>(gameEntry::bitmapTextWidth, font, label), 97 + at<short>(font, 0x13)};
    {
        Paint paint(nullptr);
        puzzle::keyArtwork(paint.canvas);
        at<P>(paint.canvas, 0x64) = font;
        actionIcons::rgb(paint.canvas, 208, 208, 208);
        int x = at<int>(self, 0x14), y = at<int>(self, 0x18) + box.top;
        invoke(gameEntry::copyBitmapText, paint.canvas, x + box.left, y, label);
        invoke(gameEntry::copyBitmapText, paint.canvas, x + box.right + 5, y, self + 0xcd0);
    }
    self[0xc9f] |= 2;
}

extern "C" void __fastcall NamePanelTimer(P self, void *, int timer)
{
    using namespace controlPaint;
    invoke(0x441d75, self, timer);
    switch (timer) {
    case 0: {
        if (!(self[0xc9f] & 2)) return;
        const Region &label = at<Region>(self, 0xca0);
        int x = at<int>(self, 0x14) + label.right + 5 + at<int>(self, 0xcb8);
        if (self[0xce2]) x -= invoke<int>(gameEntry::bitmapTextWidth, at<P>(self, 0x196), self + 0xce2);
        int y = at<int>(self, 0x18) + label.bottom;
        int visible = (at<int>(self, 0xcb0) ^= 1);
        P canvas;
        {
            Paint paint(nullptr);
            canvas = paint.canvas;
            canvas[0x5e] &= ~8;
            SelectCanvasRaster(canvas, nullptr, canvas[0x5e] >> 4, -1);
            int gray = visible ? 255 : 0;
            actionIcons::rgb(canvas, gray, gray, gray);
            solidRow(canvas, {x, y, x+7, y});
        }
        enableTransparency(canvas);
        break;
    }
    case 1:
        if (P animation = at<P>(self, 0xce5))
            if (!invoke<int>(0x4735e5, animation, 0)) self[0xced] = 1;
        break;
    case 101: {
        int &remaining = at<int>(self, 0xce9);
        if (remaining > 0 && --remaining == 0) invoke(0x456808, self);
        break;
    }
    }
}
