extern "C" void __fastcall RefreshTravelView(P self, void *, int redraw, int destination)
{
    using views::invoke;
    if (destination >= 0) at<int>(self, 0xd2) = destination;
    invoke(0x4271de, self);
    invoke(0x425e31, self);
    invoke(0x42683b, self);
    P panel = at<P>(gameAbi::slot(gameSlot::rootView), 0xc0);
    if (!redraw || (panel[0x2c] & 2)) return;
    P canvas = at<P>(self, 12);
    invoke<int>(gameEntry::selectCanvasRaster, canvas, 0, -1);
    P target = invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), P{});
    P parent = at<P>(self, 0x10);
    auto bounds = at<raster::Region>(self, 0xea);
    CopyCanvasRegion(target, nullptr, at<int>(parent, 0x14) + bounds.left,
                     at<int>(parent, 0x18) + bounds.top, canvas, bounds);
    invoke(gameEntry::finishWindowPaint, puzzle::manager());
}

extern "C" int __fastcall CheckTravelMedia(P self, void *)
{
    int destination = at<int>(self, 0xd2);
    if (destination < 0) return 0;
    unsigned mask = views::invoke<unsigned char>(0x4254f1, self, destination);
    return (mask & installedMedia::mask) != 0;
}

extern "C" void __fastcall MarkTravelTab(P self, void *, int index)
{
    P canvas = at<P>(self, 0x101);
    int x = game<short *>(0x53b410)[index];
    raster::Region bounds{x, 141, x + 34, 150};
    raster::state(canvas).filled = 1;
    actionIcons::rgb(canvas, 255, 0, 0);
    views::invoke(gameEntry::drawCanvasRectangle, canvas, bounds);
    views::dispatch(self, 0xf0, bounds);
}
