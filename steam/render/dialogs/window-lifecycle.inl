namespace controlPaint {
// The outer paint scope saves the canvas state. The limits also constrain
// nested child paints, which start with their own window bounds.
static void limitPaint(P canvas, const Region &area)
{
    auto &clip = at<Region>(canvas, 0x20);
    auto &limits = at<Region>(canvas, 0x30);
    Region screen{0, 0, raster::state(canvas).width - 1, raster::state(canvas).height - 1};
    limits = intersectInclusive(area, screen);
    clip = intersectInclusive(clip, limits);
}
}

extern "C" void __fastcall PaintDialogInterior(P self, void *)
{
    using namespace controlPaint;
    if (!gameUI::isVisible(self)) return;
    Paint paint(self);
    limitPaint(paint.canvas, at<Region>(self, 0x9c));
    dispatch(self, 0xb4);
}

extern "C" void __fastcall RepaintWindowArea(P self, void *, const raster::Region *area)
{
    using namespace controlPaint;
    if (!area || !gameUI::isVisible(self)) return;
    Paint paint(nullptr);
    limitPaint(paint.canvas, *area);
    dispatch(self, 0xb4);
    for (P child = at<P>(self, 0x34); child; child = at<P>(child, 0x3c)) {
        const auto &box = at<Region>(child, 0x14);
        if (box.top <= area->bottom && box.bottom >= area->top &&
            box.left <= area->right && box.right >= area->left)
            dispatch(child, 0xb4);
    }
}

extern "C" void __fastcall HideGameWindow(P self, void *, int restore)
{
    using namespace controlPaint;
    if (!*game<int *>(0x5420d4) || !at<int>(self, 4)) return;
    int &outer = *game<int *>(0x55ea60);
    int saved = outer;
    outer = 0;
    for (P child = at<P>(self, 0x34); child; child = at<P>(child, 0x3c))
        dispatch(child, 0xa8, restore);
    if (saved) outer = saved;

    P &snapshot = at<P>(self, 0x10);
    if (snapshot && restore && at<int>(self, 12) && at<int>(self, 4)) {
        Paint paint(self);
        paint.canvas[0x5e] &= ~8;
        SelectCanvasRaster(paint.canvas, nullptr, 0, -1);
        BlitCanvas(paint.canvas, nullptr, at<int>(self, 0x14), at<int>(self, 0x18), snapshot);
        dispatch(snapshot, 0x20, 1);
        snapshot = nullptr;
    } else if (snapshot && !restore) {
        dispatch(snapshot, 0x20, 1);
        snapshot = nullptr;
    }
    at<int>(self, 4) = at<int>(self, 8) = 0;
}

extern "C" void __fastcall CloseGameWindow(P self, void *)
{
    using namespace views;
    dispatch(self, 0xa8, 1);
    for (P child = at<P>(self, 0x34); child;) {
        P next = at<P>(child, 0x3c);
        dispatch(child, 0x9c, 1);
        child = next;
    }
    P manager = puzzle::manager();
    if (gameView::windows(manager).capture == self) gameUI::dropCapture(self);
    P &focus = gameView::windows(manager).focus;
    if (focus == self) {
        P parent = at<P>(self, 0x30);
        if (!parent) focus = nullptr;
        else {
            invoke(0x4c0938, self);
            if (focus == self && !dispatch<int>(parent, 0xac)) focus = nullptr;
        }
    }
    invoke(0x4bfba9, self, self);
}

extern "C" void __fastcall GameWindowCharacter(P self, void *, int key)
{
    using namespace views;
    if (key >= 'A' && key <= 'Z') key += 'a' - 'A';
    if ((key >= 'a' && key <= 'z') || (key >= '0' && key <= '9')) {
        // A label mnemonic moves focus to the next eligible control.
        // Only a mnemonic on the control itself also activates it.
        for (P child = at<P>(self, 0x34); child; child = at<P>(child, 0x3c)) {
            if ((child[0x2c] & 8) || invoke<unsigned char>(0x4c120b, child) != key) continue;
            for (P target = child; target; target = at<P>(target, 0x3c)) {
                if (!(target[0x2d] & 4) || !gameUI::isVisible(self) || (target[0x2c] & 10)) continue;
                dispatch(target, 0xac);
                if (target == child) dispatch(target, 0x34);
                return;
            }
            return;
        }
        return;
    }
    if (key == VK_TAB) invoke(GetKeyState(VK_SHIFT) < 0 ? 0x4c0af2 : 0x4c0938, self);
    else if (key == VK_ESCAPE) dispatch(self, 0x10);
    else if (key != VK_SPACE) {
        if (P parent = at<P>(self, 0x30)) dispatch(parent, 0x28, key);
    }
}

extern "C" void __fastcall DrawButtonFocus(P self, void *, P canvas)
{
    const auto &r = at<raster::Region>(self, 0x14);
    raster::state(canvas).ink = *game<Pixel *>(0x594058);
    unsigned pixel{};
    for (int x = r.left + 3; x < r.right - 2; x += 2) {
        DrawCanvasPixel(canvas, nullptr, &pixel, x, r.top + 2);
        DrawCanvasPixel(canvas, nullptr, &pixel, x, r.bottom - 2);
    }
    for (int y = r.top + 3; y < r.bottom - 2; y += 2) {
        DrawCanvasPixel(canvas, nullptr, &pixel, r.left + 2, y);
        DrawCanvasPixel(canvas, nullptr, &pixel, r.right - 2, y);
    }
}

extern "C" void __fastcall LoadPictureFrame(P self, void *, P resource, int)
{
    using namespace controlPaint;
    Region box = at<Region>(self, 0x14);
    Paint paint(nullptr);
    P &frame = at<P>(self, 0x88);
    if (frame) dispatch(frame, 0x20, 1);
    frame = nullptr;
    int width = abs(box.right - box.left) - 3, height = abs(box.bottom - box.top) - 3;
    if (width <= 0 || height <= 0) return;
    frame = dispatch<P>(gameView::windows().screen, 0x1c, width, height);
    if (!frame) return;
    alignas(4) unsigned char image[48]{};
    invoke(0x4dafc2, image, resource);
    if (P source = invoke<P>(gameEntry::tgaCanvas, image, 1, at<int>(frame, 16)))
        StretchCanvasRegion(frame, nullptr, box, source, at<Region>(source, 0x20));
    invoke(gameEntry::destroyTga, image);
}

extern "C" void __fastcall PaintPuzzlePiece(P self, void *, P piece, P panel, int flags)
{
    using namespace controlPaint;
    Region box = pieces::info(piece).bounds;
    P image = pieces::info(piece).image;
    if (!image) return;
    int percent = pieces::info(piece).scale;
    if (percent == 100) {
        PieceBlit(panel, nullptr, box.left, box.top, image);
    } else {
        int width = abs(box.right - box.left) + 1, height = abs(box.bottom - box.top) + 1;
        int w = std::max(1, width * percent / 100), h = std::max(1, height * percent / 100);
        box.left += (width - w) / 2;
        box.top += (pieces::info(piece).flags & 8) ? height - h : (height - h) / 2;
        box.right = box.left + w - 1;
        box.bottom = box.top + h - 1;
        StretchCanvasRegion(panel, nullptr, box, image, {0, 0, width - 1, height - 1});
    }
    if (flags & 1) {
        Paint paint(nullptr);
        CopyCanvasRegion(paint.canvas, nullptr, at<int>(self, 0x14) + box.left,
                         at<int>(self, 0x18) + box.top, panel, box);
    }
}
