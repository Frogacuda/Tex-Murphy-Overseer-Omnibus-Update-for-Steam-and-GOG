namespace controlPaint {
static unsigned shade(P rgb, int amount)
{
    unsigned color = 0;
    for (int i = 0; i < 3; ++i)
        color |= unsigned((rgb[i] + amount) & 255) << (8 * i);
    return color;
}

static void buttonGradient(P canvas, Region box)
{
    P theme = game<P>(0x594018);
    FillCanvasGradient(canvas, nullptr, box, shade(theme + 0x27, 0), shade(theme + 0x2a, 0), 4);
}

static void outlineBox(P canvas, Region box)
{
    position(canvas, box.left, box.top);
    CanvasLineTo(canvas, nullptr, box.right, box.top);
    CanvasLineTo(canvas, nullptr, box.right, box.bottom);
    CanvasLineTo(canvas, nullptr, box.left, box.bottom);
    CanvasLineTo(canvas, nullptr, box.left, box.top);
}
}

// Controls may repaint into this panel before the compositor sees it.
// Keep the title bounds on the dialog for hit testing and drag capture.
extern "C" void __fastcall PaintDialogPanel(P self, void *)
{
    using namespace controlPaint;
    using views::invoke;
    if (!gameUI::isVisible(self)) return;
    Paint paint(self);
    P canvas = paint.canvas;
    Region box = at<Region>(self, 0x14);
    Region &title = at<Region>(self, 0x9c);
    int border = at<int>(self, 0xf9);
    P manager = puzzle::manager();
    P font = gameView::windows(manager).captionFont;
    if (at<int>(self, 0xc8) && font) {
        title = {box.left + border, box.top + border, box.right - border,
                 box.top + 2 * border + at<P>(font, 0)[9]};
    }
    raster::state(canvas).filled = 1;
    pen(self, canvas, 0x50);
    bool translucent = at<int>(self, 0x90) && raster::state(canvas).bits > 15;
    SelectCanvasRaster(canvas, nullptr, translucent ? 5 : 0, translucent ? 128 : -1);
    if (P image = at<P>(self, 0xd1)) {
        int w = at<int>(image, 8), h = at<int>(image, 12);
        if (w > 0 && h > 0) {
            bool repeat = at<int>(self, 0xd5) != 0;
            for (int y = box.top; y <= box.bottom; y += h) {
                for (int x = box.left; x <= box.right; x += w) {
                    CopyCanvasRegion(canvas, nullptr, x, y, image, {0, 0, w - 1, h - 1});
                    if (!repeat) break;
                }
                if (!repeat) break;
            }
        }
    } else {
        FillCanvasGradient(canvas, nullptr, box, shade(self + 0x50, 10), shade(self + 0x50, -30), 8);
    }
    if (border) {
        invoke(gameEntry::shadeViewBorder, self, canvas, box, border, 1);
        invoke(gameEntry::lowerBorder, self, canvas, Region{title.left, title.bottom, title.right, title.bottom + 1});
    }
    raster::state(canvas).ink = *game<Pixel *>(0x594058);
    outlineBox(canvas, box);
    P text = at<P>(self, 0x28);
    if (!text || !font) return;
    int x = title.left + title.width() / 2 - invoke<int>(gameEntry::smoothTextWidth, font, text) / 2;
    int y = title.top + border / 2 + 3;
    for (int shadow = invoke<int>(0x4c82c6, manager, 1) ? 1 : 0; shadow >= 0; --shadow) {
        pen(self, canvas, shadow ? 0x62 : 0x59);
        position(canvas, x + shadow, y + shadow);
        DrawAntialiasedText(font, nullptr, canvas, text, 0);
    }
}
