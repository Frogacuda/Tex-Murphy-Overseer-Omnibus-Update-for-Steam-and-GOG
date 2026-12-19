namespace panes
{
static int sideHover(P self, int x, int y, bool travel)
{
    if (self[0x2c] & 8) return 0;
    if (travel && at<int>(self, 0x10c) == *game<P>(0x567958)) {
        at<int>(self, 0x10c) = !*game<P>(0x567958);
        views::invoke(0x4276f4, *game<P *>(0x53b118));
    }
    if (at<int>(self, travel ? 0x144 : 0x12c)) return 1;
    auto inside = [&](unsigned offset) {
        return buttonInput::inside(at<raster::Region>(self, offset), x, y);
    };
    auto excluded = [&](unsigned offset) {
        return views::invoke<int>(0x4473f1, at<P>(self, offset), x, y);
    };
    bool hit = false;
    switch (state(self)) {
    case Open: case Pinned:
        hit = inside(0xd0) && !excluded(travel ? 0xfc : 0xe8);
        if (!hit && state(self) != Pinned) {
            views::invoke(0x40739d, self);
            if (!travel && at<int>(self, 0x114)) {
                views::invoke(gameEntry::killTimer, puzzle::manager(), 20, self);
                at<int>(self, 0x114) = 0;
            }
        }
        break;
    case Docked:
        hit = inside(0xc0) && !excluded(travel ? 0x100 : 0xec);
        if (hit) {
            if (inside(0xa0)) StartPanePreview(self, nullptr);
        } else if (at<int>(self, travel ? 0x130 : 0x118)) {
            views::invoke(travel ? 0x43ae4a : 0x44026c, self);
        }
        break;
    case Leaving:
        hit = inside(0xd0) && !excluded(travel ? 0xfc : 0xe8);
        if (hit) views::invoke(0x4073f8, self);
        else if (travel ? x > at<int>(self, 0xd8) + 60 : x < at<int>(self, 0xd0) - 60)
            FoldPane(self, nullptr, 1);
        break;
    default:
        hit = inside(0xa0);
        if (hit && state(self) == Closed) StartPanePreview(self, nullptr);
        if (!hit && state(self) == Preview) StopPanePreview(self, nullptr, 1);
    }
    return updateHover(self, hit);
}
}

extern "C" int __fastcall HoverTravelPane(P self, void *, int x, int y)
{
    return panes::sideHover(self, x, y, true);
}

extern "C" int __fastcall HoverInventoryPane(P self, void *, int x, int y)
{
    return panes::sideHover(self, x, y, false);
}
