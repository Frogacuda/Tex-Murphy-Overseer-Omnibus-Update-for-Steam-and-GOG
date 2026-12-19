extern "C" void __cdecl ClearCaptionCanvas(P canvas)
{
    actionIcons::rgb(canvas, 0, 0, 0);
    at<int>(canvas, 0x58) = 1;
    auto &flags = at<unsigned short>(canvas, 0x5e);
    flags &= ~8u;
    views::invoke<int>(0x4a3d76, canvas, (flags >> 4) & 15, -1);
    views::invoke(0x4a4cfa, canvas, 0, 0, 310, 30);
    flags |= 8;
    views::invoke<int>(0x4a3d76, canvas, (flags >> 4) & 15, -1);
}

extern "C" void __fastcall ApplyCursorClip(P self, void *, const raster::Region *bounds)
{
    // The original clamped a temporary mouse position and discarded it.
    // Confine maps the requested bounds through the current viewport.
    at<raster::Region>(self, 0x24) = *bounds;
    LimitCursor(self, nullptr, bounds->left, bounds->top, bounds->right, bounds->bottom);
}
