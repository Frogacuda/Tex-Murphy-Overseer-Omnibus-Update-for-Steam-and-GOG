namespace inventoryPaint {
using raster::Region;

static Region slotBox(P inventory, int index)
{
    P corners = inventory + 0x7a + 8 * index;
    int x = at<short>(corners, 0), y = at<short>(corners, 2);
    int right = at<short>(corners, 4), bottom = at<short>(corners, 6);
    return {std::min(x, right), std::min(y, bottom), std::max(x, right), std::max(y, bottom)};
}

static P bindIcon(P inventory, P item)
{
    P icon = at<P>(inventory, 4);
    at<P>(icon, 0x44) = at<P>(item, 2);
    at<P>(icon, 0x94) = at<P>(item, 6);
    return icon;
}

static void mark(P panel, Region box, bool outline)
{
    at<int>(panel, 0x58) = !outline;
    at<Pixel>(panel, 0x90) = *game<Pixel *>(outline ? 0x59400c : 0x594058);
    DrawCanvasRectangle(panel, nullptr, box.left, box.top, box.right, box.bottom);
}
}

extern "C" void __fastcall PaintInventorySlot(P self, void *, int index, int id)
{
    using namespace inventoryPaint;
    // A carried item keeps an empty recess. An unused slot restores the
    // original panel, including the two-pixel rim. Neither is an item ID.
    constexpr int vacant = -1, carried = -2;
    if (id >= 0 && id == at<short>(self, 0x31e)) id = carried;
    bool outline = id >= 0 && !(game<P>(0x567c17)[id] & 4);
    P tag = self + 0x20 + 3 * index;
    short &last = at<short>(tag, 0);
    if (last == id && tag[2] == static_cast<unsigned char>(outline)) return;
    Region box = slotBox(self, index);
    P panel = at<P>(self, 0x10);
    tag[2] = 0;
    if (id == vacant) {
        Region rim{box.left-2, box.top-2, box.right+2, box.bottom+2};
        CopyCanvasRegion(panel, nullptr, rim.left, rim.top, at<P>(self, 12), rim);
    } else {
        puzzle::keyArtwork(panel);
        if (last == vacant) BlitCanvas(panel, nullptr, box.left-2, box.top-2, at<P>(self, 8));
        else mark(panel, box, false);
        if (id >= 0) {
            if (P item = views::invoke<P>(0x467f13, self, id)) {
                BlitCanvas(panel, nullptr, box.left, box.top, bindIcon(self, item));
                if (outline) mark(panel, box, true);
                tag[2] = outline;
            }
        }
    }
    last = static_cast<short>(id);
}

extern "C" void __fastcall RefreshInventorySlots(P self, void *, int present)
{
    using namespace controlPaint;
    P panel = at<P>(self, 0x10);
    Region area{at<short>(self, 0x7a)-2, at<short>(self, 0x7c)-2,
                at<int>(panel, 8)-1, at<int>(panel, 12)-1};
    invoke(0x468184, self);
    invoke(0x467e1e, self);
    P root = gameAbi::slot(gameSlot::rootView);
    if (!present || !root || !at<P>(root, 0xb8) || (at<P>(root, 0xb8)[0x2c] & 2)) return;
    P owner = at<P>(self, 0x14);
    SelectCanvasRaster(panel, nullptr, 0, -1);
    Paint paint(nullptr);
    CopyCanvasRegion(paint.canvas, nullptr, at<int>(owner, 0x14) + area.left,
                     at<int>(owner, 0x18) + area.top, panel, area);
}

extern "C" void __fastcall RestoreInventorySlider(P self, void *, P canvas)
{
    int x = *game<int *>(0x564838), y = *game<int *>(0x564834) + at<int>(self, 0x104);
    raster::Region box{x, y, x + *game<int *>(0x56483c), y + *game<int *>(0x564840)};
    int mode = at<int>(self, 0x90);
    P art = at<P>(self, 0x84);
    if (canvas && (mode == 5 || mode == 6 || at<int>(self, 0x94))) {
        SelectCanvasRaster(canvas, nullptr, 0, -1);
        CopyCanvasRegion(canvas, nullptr, at<int>(self, 0x11c), at<int>(self, 0x120), art, box);
    }
    CopyCanvasRegion(at<P>(self, 0x88), nullptr, x, y, art, box);
}

extern "C" void __fastcall PaintInventoryHeader(P self, void *)
{
    bool large = raster::state(gameView::windows().screen).height == 600;
    P art = at<P>(self, 0x84), panel = at<P>(self, 0x88);
    raster::Region header{0, 0, at<int>(art, 8)-1, large ? 135 : 108};
    auto key = game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey);
    key(panel);
    CopyCanvasRegion(panel, nullptr, 0, 0, art, header);
    if (!at<int>(self, 0x130) && at<P>(self, 0x134))
        DrawPointerFrame(at<P>(self, 0x134), nullptr, panel, large ? 320 : 259, large ? 95 : 74);
    int mode = at<int>(self, 0x90);
    if (mode == 5 || mode == 6) {
        controlPaint::Paint paint(self);
        key(paint.canvas);
        CopyCanvasRegion(paint.canvas, nullptr, at<int>(self, 0x14), at<int>(self, 0x18), panel, header);
    }
}

extern "C" void __fastcall InventoryHintTimer(P self, void *, int timer)
{
    using namespace views;
    if (timer != 20) return invoke(0x406fc2, self, timer);
    invoke(0x44026c, self);
    LONG x{}, y{};
    ReadCursorPosition(puzzle::cursor(), nullptr, &x, &y);
    int id = at<int>(self, 0x110);
    bool header = InventoryHit(self, nullptr, x, y) != 0;
    if (!header && id == -1) return;
    char text[61]{};
    gameUI::getString(gameAbi::slot(gameSlot::resources), header ? 3223 : 4000 + id, text, 60);
    raster::Region box{x-8, y+24, x+16, y+24};
    P storage = allocate(0x90);
    at<P>(self, 0x118) = storage ? invoke<P>(0x447500, storage, self, box, text) : nullptr;
}

extern "C" void __fastcall PaintExaminationMatte(P self, void *)
{
    using namespace controlPaint;
    // Only document previews on the interface need a painted surround.
    // An inspection or board already has a compositor-owned matte.
    if (display && display->page!=Page::Interface) return;
    P screen = gameView::windows().screen;
    const auto &r = at<Region>(self, 0x14);
    int right = at<int>(screen, 8)-1, bottom = at<int>(screen, 12)-1;
    Paint paint(nullptr);
    P canvas = paint.canvas;
    Pixel black{};
    dispatch(canvas, 0x28, &black, 0, 0, 0);
    raster::state(canvas).filled = 1;
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    if (r.top > 0) DrawCanvasRectangle(canvas, nullptr, 0, 0, right, r.top-1);
    if (r.left > 0) DrawCanvasRectangle(canvas, nullptr, 0, r.top, r.left-1, r.bottom);
    if (r.right < right) DrawCanvasRectangle(canvas, nullptr, r.right+1, r.top, right, r.bottom);
    if (r.bottom < bottom) DrawCanvasRectangle(canvas, nullptr, 0, r.bottom+1, right, bottom);
}

// Each response is an 82-byte record with a trailing action byte.
static void drawResponseRows(P self, P panel)
{
    using namespace controlPaint;
    Region box = at<Region>(self, 0x14);
    Region bounds{0, 0, abs(box.right-box.left), abs(box.bottom-box.top)};
    int border = *game<int *>(0x53b88c), margin = *game<int *>(0x53b888);
    SelectCanvasRaster(panel, nullptr, 5, 64);
    at<Pixel>(panel, 0x90) = *game<Pixel *>(0x594058);
    at<int>(panel, 0x58) = 1;
    DrawCanvasRectangle(panel, nullptr, 0, 0, bounds.right, bounds.bottom);
    invoke(gameEntry::shadeViewBorder, self, panel, bounds, border, 1);
    SelectCanvasRaster(panel, nullptr, 0, -1);
    P icon = at<P>(self, 0x222), font = at<P>(self, 0x22a);
    int height = at<int>(self, 0x296);
    for (int i = 0; i < at<int>(self, 0x28e); ++i) {
        int top = margin + i * height;
        game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(panel);
        Region row{margin+3, top+3, at<int>(panel, 8)-margin-3, top+height-3};
        invoke(gameEntry::shadeViewBorder, self, panel, row, 1, 0);
        SelectCanvasRaster(panel, nullptr, 0, -1);
        BlitCanvas(panel, nullptr, margin + border, top + (height-at<int>(icon, 12))/2, icon);
        panel[0x5e] &= ~8;
        SelectCanvasRaster(panel, nullptr, 0, -1);
        int x = margin + at<int>(icon, 8) + 8, y = top + at<int>(self, 0x29a);
        P text = self + 0x84 + 82*i;
        for (int shadow : {1, 0}) {
            at<Pixel>(panel, 0x90) = *game<Pixel *>(shadow ? 0x594058 : 0x594008);
            position(panel, x + shadow, y + shadow);
            DrawAntialiasedText(font, nullptr, panel, text, 0);
        }
    }
}

extern "C" void __fastcall PaintResponsePanel(P self, void *)
{
    using namespace controlPaint;
    if (!gameUI::isVisible(self) || (self[0x2c] & 2)) return;
    P backdrop = at<P>(self, 0x21e);
    if (backdrop && at<int>(self, 0x2a2)) {
        Paint paint(nullptr);
        BlitCanvas(paint.canvas, nullptr, 0, 0, backdrop);
    }
    at<int>(self, 0x2a2) = 0;
    P saved = at<P>(self, 0x10);
    if (!saved) return;
    Region source{0, 0, at<int>(saved, 8), at<int>(saved, 12)};
    P panel = at<P>(self, 0x226) = invoke<P>(gameEntry::extractCanvasRegion, saved, source);
    if (!panel) return;
    drawResponseRows(self, panel);
    CaptureSceneBackdrop(self, nullptr);
    {
        Paint paint(self);
        BlitCanvas(paint.canvas, nullptr, at<int>(self, 0x14), at<int>(self, 0x18), panel);
    }
    dispatch(panel, 0x20, 1);
    at<P>(self, 0x226) = nullptr;
}

extern "C" void __fastcall SelectResponseRow(P self, void *, int index)
{
    using namespace views;
    P *conversation = game<P *>(gameSlot::script);
    at<int>(*conversation, 7) = index+1;
    int action = self[0xd5 + index*82];
    if (action == 1 || action == 2) {
        P panel = at<P>(gameAbi::slot(gameSlot::rootView), action == 1 ? 0xac : 0xb8);
        dispatch(panel, 0xa8, 1);
        gameUI::setRestore(panel);
        dispatch(panel, 0xa4);
        gameUI::enableWindow(panel);
        invoke(gameEntry::resumePanelTransition, panel, 1, 1);
        (*conversation)[0x20 + action] = 1;
    } else {
        (*conversation)[0x20] = 1;
    }
}
