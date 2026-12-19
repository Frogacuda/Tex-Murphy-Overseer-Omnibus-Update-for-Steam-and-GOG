namespace gearPanel {
using raster::Region;

struct Grid { int columns, rows; };
struct Placement { int x, y; };
struct Layout {
    Placement origin;
    int animation[2];
    Grid primary;
    Placement overlay;
    int offset;
    Grid secondary;
};
static_assert(sizeof(Layout) == 44);

Region firstFrame(P image, Grid grid)
{
    if (!image || grid.columns <= 0 || grid.rows <= 0) return {-1, -1, -1, -1};
    return {0, 0, at<int>(image, 8) / grid.columns - 1, at<int>(image, 12) / grid.rows - 1};
}
}

extern "C" void __fastcall InitializeGearPanel(P self, void *)
{
    using namespace gearPanel;
    StartPatternDialog(self, nullptr);
    const auto *layout = game<Layout *>(0x53ac08);
    P gears[3];
    for (int i = 0; i < 3; ++i) {
        P gear = gears[i] = self + 0x4db + i * 88;
        P image = at<P>(self, 0x139 + i * 8);
        const Layout &spec = layout[i];
        at<P>(gear, 0) = image;
        at<Placement>(gear, 4) = spec.origin;
        at<Region>(gear, 12) = firstFrame(image, spec.primary);
        std::memcpy(gear + 32, spec.animation, sizeof(spec.animation));
        at<Grid>(gear, 40) = spec.primary;
        P overlay = i == 1 ? nullptr : at<P>(self, i == 0 ? 0x169 : 0x171);
        at<P>(gear, 48) = overlay;
        at<Placement>(gear, 52) = spec.overlay;
        at<int>(gear, 60) = spec.offset;
        at<Grid>(gear, 64) = spec.secondary;
        if (overlay) at<Region>(gear, 72) = firstFrame(overlay, spec.secondary);
    }

    auto &last = at<Region>(gears[2], 12);
    at<Region>(self, 0x64b) = {layout[0].origin.x, layout[1].origin.y,
                               layout[2].origin.x + last.right, layout[2].origin.y + last.bottom};
    // The middle gear overlaps both outer gears.
    for (int i : {0, 2, 1}) views::invoke(0x41a528, self, at<P>(self, 0x101), gears[i]);

    for (int i = 0; i < 3; ++i) {
        P strip = self + 0x5e3 + i * 32;
        P image = at<P>(self, 0x151 + i * 8);
        at<P>(strip, 0) = image;
        at<Placement>(strip, 4) = game<Placement *>(0x53ac90)[i];
        at<Region>(strip, 16) = firstFrame(image, {7, 1});
    }
    if (!(self[0x249] & 1)) {
        views::invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
        views::dispatch(self, 0xa4);
        views::invoke(gameEntry::speechInstructions, self, 96, 16, 1);
        self[0x249] |= 1;
        views::invoke(gameEntry::showGamePointer, puzzle::cursor());
    }
}
