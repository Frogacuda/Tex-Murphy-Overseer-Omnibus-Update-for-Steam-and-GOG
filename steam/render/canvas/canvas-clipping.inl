extern "C" void __cdecl ClearCaptionCanvas(P canvas)
{
    actionIcons::rgb(canvas, 0, 0, 0);
    raster::state(canvas).filled = 1;
    auto &flags = raster::state(canvas).flags;
    flags &= ~8u;
    views::invoke<int>(gameEntry::selectCanvasRaster, canvas, (flags >> 4) & 15, -1);
    views::invoke(gameEntry::drawCanvasRectangle, canvas, 0, 0, 310, 30);
    flags |= 8;
    views::invoke<int>(gameEntry::selectCanvasRaster, canvas, (flags >> 4) & 15, -1);
}

extern "C" void __fastcall ApplyCursorClip(P self, void *, const raster::Region *bounds)
{
    // The original clamped a temporary mouse position and discarded it.
    // Confine maps the requested bounds through the current viewport.
    at<raster::Region>(self, 0x24) = *bounds;
    LimitCursor(self, nullptr, bounds->left, bounds->top, bounds->right, bounds->bottom);
}
