extern "C" P __fastcall InitChoicePanel(P self, void *, P parent)
{
    using views::invoke;
    invoke(0x403f80, self, parent, 0, game<P>(0x53fdc0), -1, -1, 0);
    at<P>(self, 0) = game<P>(0x52cdc0);
    at<P>(self, 0xe8) = nullptr;
    P resources = gameAbi::slot(gameSlot::resources);
    at<P>(self, 0xec) = invoke<P>(gameEntry::readSmoothFont, resources, game<P>(0x53fde0), game<P>(0x53fdd0));
    memset(self + 0x134, 0, 12);
    memset(self + 0x144, 0, 2 * notes::capacity * 4);
    PlaceChoicePanel(self, nullptr);
    auto quad = [](int index) -> P {
        P storage = views::allocate(0x50);
        return storage ? views::invoke<P>(0x4470ac, storage, game<P>(0x53fc18 + index * 16)) : nullptr;
    };
    for (int i = 0; i < 14; ++i) at<P>(self, 0xf8 + i * 4) = quad(i);
    at<P>(self, 0xf0) = quad(12);
    at<P>(self, 0xf4) = quad(13);
    at<int>(self, 0x140) = 1;

    P image = at<P>(self, 0x84);
    at<Pixel>(image, 0xd4) = actionIcons::rgb(image, 0, 0, 0);
    image[0x5e] |= 8;
    SelectCanvasRaster(image, nullptr, image[0x5e] >> 4, -1);
    char text[12]{};
    char *done = invoke<char *>(gameEntry::getString, resources, 27, text, 10);
    at<int>(self, 0x130) = 0;
    actionIcons::rgb(image, 255, 0, 0);
    invoke(0x476dc8, self, image, 132, -7, done);
    at<int>(self, 0x130) = 0;
    at<Pixel>(image, 0xd4) = actionIcons::rgb(image, 252, 0, 252);
    actionIcons::rgb(image, 0, 0, 0);
    SelectCanvasRaster(image, nullptr, 0, -1);
    return self;
}

extern "C" void __fastcall OpenChoicePanel(P self, void *, int)
{
    using views::invoke;
    P image = at<P>(self, 0x84);
    int steps = std::max(1, at<int>(self, 0xe0));
    int increment = at<int>(image, 12) * 256 / steps;
    views::dispatch(self, 0xa8, 1);
    auto &open = at<raster::Region>(self, 0xd0);
    views::dispatch(self, 0xbc, open.left, open.top);
    views::dispatch(self, 0xc0, open.right, open.bottom, 1);
    P manager = puzzle::manager();
    P &background = at<P>(self, 0x10);
    if (!background && at<int>(self, 12)) {
        P screen = invoke<P>(gameEntry::beginWindowPaint, manager, P{});
        background = invoke<P>(gameEntry::extractCanvasRegion, screen, open);
        invoke(gameEntry::finishWindowPaint, manager);
    }

    P page = at<P>(self, 0x88);
    P frame = views::dispatch<P>(image, 0x1c, at<int>(image, 8), at<int>(image, 12));
    if (frame && page && at<int>(page, 12) > 0) {
        controlPaint::MovingArt motion(page, steps > 1 && background);
        int height = at<int>(page, 12);
        DWORD tick = PanelClock();
        for (int step = 1; step <= steps; ++step) {
            int visible = step == steps ? height : step * increment / 256;
            bool drawn = false;
            if (step < steps && visible > 0 && visible < height) {
                controlPaint::Paint paint(self);
                int dx = 33 - 33 * visible / height;
                int width = std::min(at<int>(page, 8), at<int>(frame, 8) - dx);
                if (width > 0)
                    drawn = motion.show(paint.canvas, open.left + dx, open.top + height - visible,
                                        {0, 0, width - 1, visible - 1});
            }
            if (drawn) {
                tick = PanelWait(tick + 10);
                continue;
            }
            motion.clear();
            BlitCanvas(frame, nullptr, 0, 0, background);
            game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(frame);
            raster::Region strip{0, 0, at<int>(page, 8), visible};
            CopyCanvasRegion(frame, nullptr, 33 - 33 * visible / height, height - visible, page, strip);
            P screen = invoke<P>(gameEntry::beginWindowPaint, manager, self);
            screen[0x5e] &= ~8;
            SelectCanvasRaster(screen, nullptr, screen[0x5e] >> 4, -1);
            CopyCanvasRegion(screen, nullptr, open.left, open.top, frame, at<raster::Region>(frame, 0x20));
            invoke(gameEntry::finishWindowPaint, manager);
            tick = PanelWait(tick + 10);
        }
    }
    at<int>(self, 4) = 1;
    puzzle::dispose(frame);
}
