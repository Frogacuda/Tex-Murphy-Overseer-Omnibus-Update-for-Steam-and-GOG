extern "C" P __fastcall InitInventoryPane(P self, void *, P parent)
{
    using namespace views;
    InitDockPane(self, nullptr, parent, 1, game<P>(0x53c81c), -1, -1, 0);
    at<P>(self, 0) = game<P>(0x52b890);
    std::memset(self + 0xe8, 0, 0x138 - 0xe8);
    at<int>(self, 0x110) = -1;

    // Same height-based choice as the top panel, independent of wide layouts.
    P screen = at<P>(puzzle::manager(), 0x1c);
    bool large = at<int>(screen, 12) == 600;
    int height = large ? 134 : 107;
    auto shape = [&](int top, int bottom) -> P {
        int points[] = {0, 0, top, 0, bottom, height, 0, height};
        P polygon = allocate(0x50);
        return polygon ? invoke<P>(0x447050, polygon, points) : nullptr;
    };
    at<P>(self, 0xe8) = shape(large ? 310 : 249, large ? 176 : 142);
    int width = large ? 400 : 320;
    at<P>(self, 0xec) = shape(width, width);
    static constexpr int sizes[][6] = {{159,11,23,33,382,223}, {197,11,25,38,480,283}};
    std::memcpy(game<P>(0x564834), sizes[large], sizeof(sizes[0]));
    P entry = game<P>(large ? 0x53c728 : 0x53c6e0);
    for (int i = 0; i < 4; ++i, entry += 18) {
        P button = createStripButton(self, entry);
        if (button && entry[0] == 2) button[0xa0] |= 1;
    }
    invoke(0x40646a, self, 109);
    auto load = game<P(__cdecl *)(P, P)>(gameEntry::loadPanelArt);
    at<P>(self, 0xf8) = load(nullptr, game<P>(0x53c824));
    P frames = load(game<P>(0x53c844), game<P>(0x53c834));
    if (P cursor = allocate(0x13c))
        at<P>(self, 0x134) = invoke<P>(0x4e1f0d, cursor, frames, 1, 12, 12, 1, 1);
    P art = at<P>(self, 0x84);
    P panel = dispatch<P>(screen, 0x1c, at<int>(art, 8), at<int>(art, 12));
    at<P>(self, 0xf0) = panel;
    BlitCanvas(panel, nullptr, 0, 0, art);
    at<P>(self, 0xf4) = dispatch<P>(screen, 0x1c, 56, 56);
    P inventory = *game<P *>(0x53f578);
    invoke(0x467fe3, inventory, self, panel, art);
    int mode = at<int>(self, 0x90);
    RefreshInventorySlots(inventory, nullptr, int(mode == 5 || mode == 6 || at<int>(self, 0x94)));
    *game<int *>(0x53c7b4) = 0;
    invoke(0x4c126f, self);
    return self;
}

extern "C" int __fastcall AnimateInventorySlot(P self, void *, int slot, int oldId, int newId, int direction)
{
    using namespace controlPaint;
    P previous = oldId < 0 ? nullptr : invoke<P>(0x467f13, self, oldId);
    P current = invoke<P>(0x467f13, self, newId);
    if (!current) return 0;
    int x = at<short>(self, 0x7a + slot * 8), y = at<short>(self, 0x7c + slot * 8);
    Region area{x, y, x + 55, y + 55};
    P panel = at<P>(self, 0x10), owner = at<P>(self, 0x14), icon = at<P>(self, 4);
    puzzle::keyArtwork(panel);
    Paint paint(nullptr);
    for (int frame = 0; frame < 28; ++frame) {
        at<int>(panel, 0x58) = 1;
        Pixel black{};
        dispatch(panel, 0x28, &black, 0, 0, 0);
        DrawCanvasRectangle(panel, nullptr, x, y, area.right, area.bottom);
        if (previous) {
            inventoryPaint::bindIcon(self, previous);
            BlitCanvas(panel, nullptr, x, y, icon);
        }
        inventoryPaint::bindIcon(self, current);
        int inset = direction == 1 ? 27 - frame : frame;
        StretchCanvasRegion(panel, nullptr, {x + inset, y + inset, area.right - inset, area.bottom - inset},
                            icon, {0, 0, 55, 55});
        if (!inset && direction == 1) inventoryPaint::mark(panel, area, true);
        CopyCanvasRegion(paint.canvas, nullptr, x + at<int>(owner, 0x14), y + at<int>(owner, 0x18), panel, area);
        if (frame != 27) game<void(__cdecl *)(int, int)>(gameEntry::waitPuzzleInput)(50, 0);
    }
    return 0;
}
