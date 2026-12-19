extern "C" void __fastcall LayoutDockPane(P self, void *)
{
    using raster::Region;
    auto screen = at<Region>(at<P>(puzzle::manager(), 4), 0x14);
    auto &closed = at<Region>(self, 0xa0);
    auto &preview = at<Region>(self, 0xb0);
    auto &open = at<Region>(self, 0xd0);
    P image = at<P>(self, 0x84);
    if (!image) return;
    int width = at<int>(image, 8), height = at<int>(image, 12);
    int x = (screen.right + 1 - width) / 2;
    int y = (screen.bottom + 1 - height) / 2;
    unsigned flags = self[0x8c];
    // The edge trigger, preview strip and fully open panel use inclusive bounds.
    if (flags & 2) {
        closed = {0, y, 0, y + height - 1};
        preview = open = closed;
        preview.right = 6;
        open.right = width - 1;
    } else if (flags & 1) {
        closed = {screen.right - 1, y, screen.right, y + height - 1};
        preview = open = closed;
        preview.left = screen.right - 6;
        open.left = screen.right + 1 - width;
    } else if (flags & 4) {
        closed = {x, 0, x + width - 1, 0};
        preview = open = closed;
        preview.bottom = 6;
        open.bottom = height - 1;
    } else {
        closed = {x, screen.bottom - 1, x + width - 1, screen.bottom};
        preview = open = closed;
        preview.top = screen.bottom - 7;
        open.top = screen.bottom + 1 - height;
    }
}

extern "C" P __fastcall InitDockPane(P self, void *, P parent, int flags, P name, int, int, int save)
{
    using views::invoke;
    at<raster::Region>(self, 0x14) = {};
    at<P>(self, 0) = game<P>(0x52a000);
    at<int>(self, 12) = 0;
    invoke(0x4bec1f, self, 0, 0, 0, 0, parent, -1, 0);
    memset(self + 0xa0, 0, 4 * sizeof(raster::Region));
    at<P>(self, 0) = game<P>(0x52a1c0);
    panes::state(self) = 0;
    at<int>(self, 12) = save;
    at<int>(self, 0x94) = at<int>(self, 0x98) = at<int>(self, 0xe4) = 0;
    at<int>(self, 0xe0) = 20;
    at<int>(self, 0x8c) = flags;
    P image = game<P(__cdecl *)(P,P)>(gameEntry::loadPanelArt)(nullptr, name);
    at<P>(self, 0x84) = at<P>(self, 0x88) = image;
    LayoutDockPane(self, nullptr);
    auto &bounds = at<raster::Region>(self, 0xa0);
    invoke(0x4bf8c0, self, bounds.left, bounds.top);
    invoke(gameEntry::windowSize, self, bounds.right, bounds.bottom, 1);
    invoke(0x4befb9, self);
    panes::state(self) = panes::Closed;
    return self;
}

extern "C" void __fastcall SetPaneDocking(P self, void *, int dock)
{
    if (!dock && panes::state(self) == panes::Docked) {
        panes::move(self, 0xa0);
        views::dispatch(self, 0x100);
        P image = at<P>(self, 0x10);
        if (image && at<int>(self, 12)) {
            P canvas = views::invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), P{});
            BlitCanvas(canvas, nullptr, at<int>(self, 0xd0), at<int>(self, 0xd4), image);
            views::invoke(gameEntry::finishWindowPaint, puzzle::manager());
        }
        panes::releaseBackground(self, false);
        views::dispatch(at<P>(self, 0x30), 0xac);
        panes::state(self) = panes::Closed;
    }
    at<int>(self, 0x94) = dock;
}
