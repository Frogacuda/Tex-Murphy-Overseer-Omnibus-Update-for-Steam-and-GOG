// The button keeps its original hover/capture state. Only the compositor
// owns the visible hint, so dismissal never restores stale screen pixels.
extern "C" void __fastcall HideButtonTip(P self, void *)
{
    if (!display || display->tipOwner != self) return;
    controlPaint::Paint paint(nullptr);
    display->tipOwner = nullptr;
    display->tip = {};
    display->tipLabel = {};
}

extern "C" void __fastcall ShowButtonTip(P self, void *)
try
{
    using views::invoke;
    using raster::Region;
    P text = at<P>(self, 0xa3);
    if (!display || !text) return;
    controlPaint::Paint paint(nullptr);
    P screen = paint.canvas;
    P font = at<P>(screen, 0x68);
    if (!font || !at<P>(font, 0)) return;
    int line = at<P>(font, 0)[9];
    int label = invoke<int>(gameEntry::smoothTextWidth, font, text);
    int width = label + invoke<int>(gameEntry::smoothTextWidth, font, game<P>(0x55eabc));
    int height = line + line / 2;
    if (width < 2 || height < 2 || width > at<int>(screen, 8) || height > at<int>(screen, 12)) return;
    Region button = at<Region>(self, 0x14);
    int x = button.right + *game<int *>(0x55ea98);
    int y = button.top + button.height() / 2 - height / 2;
    if (self[0xc6] == 1) {
        x = button.left + button.width() / 2 - width / 2;
        y = button.top - height - *game<int *>(0x55ea9c) / 2;
    }
    x = std::clamp(x, 0, at<int>(screen, 8) - width);
    y = std::clamp(y, 0, at<int>(screen, 12) - height);

    // Rasterize the original gradient, bevel and AA font once into a
    // small local image. There is no capture of the scene underneath.
    P canvas = views::dispatch<P>(screen, 0x1c, width, height);
    if (!canvas) return;
    struct Release {
        P canvas;
        ~Release() { puzzle::dispose(canvas); }
    } release{canvas};
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    raster::state(canvas).filled = 1;
    int right = width - 1, bottom = height - 1;
    controlPaint::buttonGradient(canvas, {0, 0, right, bottom});
    actionIcons::rgb(canvas, 200, 200, 200);
    controlPaint::position(canvas, 0, bottom);
    CanvasLineTo(canvas, nullptr, 0, 0);
    CanvasLineTo(canvas, nullptr, right, 0);
    actionIcons::rgb(canvas, 0, 0, 0);
    controlPaint::position(canvas, 0, bottom);
    CanvasLineTo(canvas, nullptr, right, bottom);
    CanvasLineTo(canvas, nullptr, right, 0);
    display->tipOwner = nullptr;
    display->tip = DragOverlay::sprite(display->tipPixels, x, y, canvas, 0, width, height, 0, false);
    // Keep coverage separate from the bevel for D3D11 filtering. This
    // path needs neither a captured background nor a readable text canvas.
    auto &ink = display->tipInk;
    ink.assign(size_t(width) * height, 0);
    int mark{}, span{};
    aaText::layout(at<P>(font, 0), text, width / 2 - label / 2, height / 2 - line / 2,
                   {0, 0, right, bottom}, false, mark, span,
                   [&](int left, int row, P samples, int count) {
        auto dst = ink.data() + row * width + left;
        for (int i = 0; i < count; ++i) {
            unsigned level = samples[i] >= 7 ? 8 : samples[i];
            if (level) dst[i] = aaText::weighted(0xff050505u, 32, level);
        }
    });
    display->tipLabel = {ink.data(), unsigned(width), unsigned(height),
                         {0, 0, float(width), float(height)}, float(x), float(y)};
    display->tipOwner = self;
}
OV_FAILURE_VOID
