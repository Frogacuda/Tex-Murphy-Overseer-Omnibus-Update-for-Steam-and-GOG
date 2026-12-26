extern "C" void __fastcall PlaceChoicePanel(P self, void *)
{
    auto screen = at<raster::Region>(gameView::windows().root, 0x14);
    P image = at<P>(self, 0x84);
    auto &closed = at<raster::Region>(self, 0xa0);
    closed = {screen.right - at<int>(image, 8), screen.bottom - 1, screen.right, screen.bottom};
    auto &open = at<raster::Region>(self, 0xd0);
    open = closed;
    open.top -= at<int>(image, 12) - 1;
    views::dispatch(self, 0xbc, closed.left, closed.top);
    views::dispatch(self, 0xc0, closed.right, closed.bottom, 1);
}

extern "C" void __fastcall ClickChoicePanel(P self, void *, int x, int y)
{
    using views::invoke;
    auto contains = [&](unsigned offset) {
        return invoke<int>(0x4473f1, at<P>(self, offset), x, y) != 0;
    };
    int &page = at<int>(self, 0x13c);
    if (contains(0xf0)) {
        int count = at<int>(self, 0x138);
        if (count > 1) {
            if (++page >= count) page = 0;
            invoke(0x4772c6, self, 0);
            views::dispatch(self, 0xb4);
        }
        return;
    }
    if (contains(0xf4)) {
        invoke(0x477677, self, 1);
        (gameAbi::slot(gameSlot::script))[0x21] = 0;
        views::dispatch(at<P>(gameAbi::slot(gameSlot::rootView), 0xb0), 0xd0);
        return;
    }
    for (int row = 0; row < 14; ++row) {
        if (!contains(0xf8 + row * 4)) continue;
        unsigned index = unsigned(page) * 12 + row;
        if (index >= 128 || int(index) >= at<int>(self, 0x134) || !at<P>(self, 0x144 + index * 4)) continue;
        int &selection = at<int>(self, 0x140);
        selection = at<int>(self, 0x344 + index * 4);
        invoke(0x46b854, gameAbi::slot(gameSlot::chapter), selection);
        views::dispatch(self, 0xa8, 1);
        P conversation = gameAbi::slot(gameSlot::script);
        at<int>(conversation, 11) = selection;
        conversation[0x20] = 1;
    }
}

extern "C" int __fastcall RenderOverlaySprite(P self, void *)
{
    P canvas = at<P>(self, 0x27);
    if (!canvas) return 0;
    int right = raster::state(canvas).width - 1;
    int bottom = raster::state(canvas).height - 1;
    raster::Region full{std::min(0, right), std::min(0, bottom), std::max(0, right), std::max(0, bottom)};
    at<raster::Region>(canvas, 0x20) = at<raster::Region>(canvas, 0x30) = full;
    P image = at<P>(self, 0x2b);
    if (!self[0] || !self[1] || !image) return 0;
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    BlitCanvas(canvas, nullptr, at<int>(self, 3), at<int>(self, 7), image);
    return 1;
}
