namespace puzzle
{
static void label(P self, P control, int id, P font, P ink, int flags, bool smooth)
{
    using views::invoke;
    P manager = puzzle::manager();
    P screen = invoke<P>(gameEntry::beginWindowPaint, manager, P{});
    if (!(flags & 1)) invoke(0x440c9f, self, control);
    Pixel color{};
    unsigned rgb = ink[0] | (ink[1] << 8) | (ink[2] << 16);
    views::dispatch<Pixel *>(screen, 0x2c, &color, rgb);
    at<P>(screen, smooth ? 0x68 : 0x64) = font;
    auto bounds = at<raster::Region>(control, 0x14);
    int height = smooth ? at<P>(font, 0)[9] : at<short>(font, 0x13);
    int y = bounds.top + (abs(bounds.bottom - bounds.top) + 1 - height) / 2;
    int width = abs(bounds.right - bounds.left) + 1;
    char text[102]{};
    char *cursor = invoke<char *>(gameEntry::getString, gameAbi::slot(gameSlot::resources), id, text, 100);
    using Wrap = char *(__cdecl *)(char *,int,int,char *,int *,P,int);
    bool first = true;
    while (cursor && *cursor) {
        char line[104]{};
        int pixels = 0;
        char *next = game<Wrap>(gameEntry::wrapMovieCaption)(cursor, width, 0, line, &pixels, font, smooth);
        if (!next || next <= cursor) break;
        if (first && *next) y -= 7;
        int x = bounds.left + (width - pixels) / 2;
        if (smooth) {
            at<int>(screen, 0x4c) = x;
            at<int>(screen, 0x50) = y;
            invoke(gameEntry::drawText, screen, line, 0);
        } else invoke(gameEntry::copyBitmapText, screen, x, y, line);
        cursor = next;
        first = false;
        y += 14;
    }
    invoke(gameEntry::finishWindowPaint, manager);
}
}

extern "C" void __fastcall DrawPatternLabel(P self, void *, P control, int id, P font, P ink, int flags)
{
    puzzle::label(self, control, id, font, ink, flags, false);
}

extern "C" void __fastcall DrawSmoothPatternLabel(P self, void *, P control, int id, P font, P ink, int flags)
{
    puzzle::label(self, control, id, font, ink, flags, true);
}

extern "C" void __fastcall PatternShortcut(P self, void *, int key)
{
    using views::invoke;
    if (key != VK_F1 && key != VK_F4) {
        invoke(0x4c48a6, self, key);
        return;
    }
    int topic = at<int>(self, 0x1a9);
    if (key == VK_F1 && !topic) return;
    int level = invoke<int>(0x4d4cd2, puzzle::cursor());
    int x{}, y{};
    if (level < 1) {
        invoke(gameEntry::readCursorPosition, puzzle::cursor(), &x, &y);
        invoke(0x4d4c88, puzzle::cursor(), 1);
    }
    P focus = at<P>(puzzle::manager(), 8);
    invoke(0x4c7ff1, puzzle::manager(), P{}, -1);
    if (key == VK_F1) invoke(gameEntry::showHelpRecord, gameAbi::slot(gameSlot::helpHistory), self, topic);
    else game<void(__cdecl *)()>(gameEntry::showHintPrompt)();
    invoke(0x4c807f, puzzle::manager(), P{}, -1);
    at<P>(puzzle::manager(), 8) = focus;
    if (level < 1) {
        invoke(0x4d4c3a, puzzle::cursor(), level, 1);
        invoke(gameEntry::positionGamePointer, puzzle::cursor(), x, y);
    }
}

extern "C" void __fastcall RestorePatternDialog(P self, void *)
{
    using views::invoke;
    P manager = puzzle::manager();
    puzzle::keyArtwork(at<P>(manager, 0x1c));
    invoke(0x4c23ed, self);
    views::dispatch(self, 0xe4);
    P indicator = at<P>(self, 0x1b9);
    if (!indicator) return;
    if (!(indicator[0xcc] & 0x80)) invoke(0x41c1e9, indicator);
    if (indicator[0x2d] & 2) {
        alignas(4) unsigned char draw[44]{};
        at<P>(draw, 0) = indicator;
        at<int>(draw, 28) = at<int>(indicator, 0x24);
        views::dispatch(at<P>(indicator, 0x30), 0x80, draw);
    } else {
        P screen = invoke<P>(gameEntry::beginWindowPaint, manager, P{});
        invoke(gameEntry::paintPuzzleReadout, indicator, screen, 3);
        invoke(gameEntry::finishWindowPaint, manager);
    }
}
