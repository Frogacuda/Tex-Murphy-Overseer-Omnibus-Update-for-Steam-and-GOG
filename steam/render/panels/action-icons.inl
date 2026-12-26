namespace actionIcons
{
static P &sprite(P self, int index) { return at<P>(self, 0x139 + 4 * index); }
static P mouse() { return gameView::windows().cursor; }
static void clearLabel(P self)
{
    P &label = at<P>(self, 0x1e1);
    puzzle::dispose(label, 0x9c);
    label = nullptr;
}
}

extern "C" void __fastcall CloseActionIcons(P self, void *)
{
    using namespace actionIcons;
    using views::invoke;
    if (display && display->plateOwner == self) display->plateOwner = nullptr;
    gameUI::stopTimer(puzzle::manager(), self, 31);
    invoke(gameEntry::hidePointerView, mouse(), 1);
    clearLabel(self);
    for (int i = 0; i < at<int>(self, 0x1e5) && i < 4; ++i) {
        P &icon = sprite(self, i);
        if (!icon) continue;
        invoke(0x473a72, icon);
        if (icon) {
            invoke(0x47298f, icon);
            game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(icon);
            icon = nullptr;
        }
    }
    at<int>(self, 0x1e5) = 0;
    invoke(gameEntry::showGamePointer, mouse());
}

extern "C" void __fastcall TickActionIcons(P self, void *, int)
{
    using namespace actionIcons;
    using views::invoke;
    int &active = at<int>(self, 0x1c9);
    bool hidden = active != 0;
    if (hidden) invoke(gameEntry::hidePointerView, mouse(), 1);
    ++at<unsigned>(self, 0x1dd);
    int x{}, y{};
    invoke(gameEntry::readCursorPosition, mouse(), &x, &y);
    int next = invoke<int>(0x482782, self, x, y);
    if (next != active) {
        clearLabel(self);
        ClearPanelOverlay(self, nullptr);
    }
    if (unsigned(next) < 4 && !at<int>(self, 0x1cd)) {
        if (!hidden) invoke(gameEntry::hidePointerView, mouse(), 1);
        hidden = true;
        P canvas = invoke<P>(0x4c7a71, puzzle::manager(), P{});
        keyed(canvas);
        SelectCanvasRaster(canvas, nullptr, 0, -1);
        if (!invoke<int>(0x4735e5, sprite(self, next), 0)) {
            at<int>(self, 0x1cd) = 1;
            P label = views::allocate(0x90);
            if (label) {
                int action = at<int>(self, 0x129 + next * 4);
                int textId = game<int *>(0x5401d4)[5 * action];
                P text = invoke<P>(gameEntry::lookupGameString, gameAbi::slot(gameSlot::resources), textId);
                label = invoke<P>(0x447500, label, self, at<raster::Region>(self, 0x149 + next * 16), text);
            }
            at<P>(self, 0x1e1) = label;
        }
        invoke(0x4c7dd5, puzzle::manager());
        active = next;
    }
    if (hidden) invoke(gameEntry::showGamePointer, mouse());
}

extern "C" void __fastcall PaintActionIcons(P self, void *)
{
    using namespace actionIcons;
    using views::invoke;
    P canvas = invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), P{});
    raster::state(canvas).filled = 1;
    keyed(canvas);
    // Retain only geometry. The sprite decoder still owns keyed canvas pixels.
    if (display) {
        auto &plates = display->actionPlates;
        plates.count = 0;
        plates.red = plates.green = 170.f / 255;
        plates.blue = 100.f / 255;
        plates.alpha = (255 - CanvasBlend::raster(5, 64).keep) / 255.f;
        for (int i = 0; i < 4; ++i) {
            if (!sprite(self, i)) continue;
            auto r = at<raster::Region>(self, 0x189 + 16*i);
            r.translate(canvas);
            plates.bounds[plates.count++] = {float(r.left), float(r.top), float(r.width()), float(r.height())};
        }
        display->plateOwner = self;
    }
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    for (int i = 0; i < 4; ++i) {
        if (!sprite(self, i)) continue;
        invoke(0x473a72, sprite(self, i));
        invoke(0x4735e5, sprite(self, i), 0);
        invoke(0x4739cc, sprite(self, i));
    }
    invoke(gameEntry::finishWindowPaint, puzzle::manager());
}

extern "C" P __fastcall InitActionLabel(P self, void *, P parent, raster::Region anchor, P text)
{
    using views::invoke;
    at<raster::Region>(self, 0x14) = {};
    at<P>(self, 0) = game<P>(0x52a000);
    at<int>(self, 12) = 0;
    invoke(0x4bedc8, self, text, 1, 1, 1, 1, parent, -1, 0x80);
    at<P>(self, 0) = game<P>(0x52bb80);
    P canvas = gameView::windows().screen;
    P font = raster::state(canvas).smoothFont;
    int w = invoke<int>(gameEntry::smoothTextWidth, font, at<P>(self,0x28))+8;
    int h = at<P>(font, 0)[9]+8;
    int x = anchor.right, y = anchor.bottom;
    if (x+w > raster::state(canvas).width) x = std::max(0, anchor.left-w);
    if (y+h > raster::state(canvas).height) y = anchor.top-h;
    at<int>(self,0x88) = x;
    at<int>(self,0x8c) = y;
    invoke(0x4bf8c0, self, x, y);
    invoke(gameEntry::windowSize, self, x+w, y+h, 1);
    gameUI::setRestore(self);
    invoke(0x4befb9, self);
    return self;
}

extern "C" void __fastcall PaintActionLabel(P self, void *)
{
    using views::invoke;
    controlPaint::Paint paint(self);
    P canvas = paint.canvas;
    auto bounds = at<raster::Region>(self,0x14);
    P tile = invoke<P>(0x4c832d, puzzle::manager());
    if (!tile || !canvas) return;
    int w = at<int>(tile,8), h = at<int>(tile,12);
    if (w <= 0 || h <= 0) return;
    for (int y = bounds.top; y <= bounds.bottom; y += h)
        for (int x = bounds.left; x <= bounds.right; x += w)
            invoke(gameEntry::copyCanvasRegion,canvas,x,y,tile,0,0,w-1,h-1);
    invoke(gameEntry::raiseBorder,self,canvas,bounds);
    P label = views::dispatch<P>(self,0xcc);
    auto draw = [&](int inset, Pixel color) {
        raster::state(canvas).penX = bounds.left+inset;
        raster::state(canvas).penY = bounds.top+inset;
        raster::state(canvas).ink = color;
        invoke(gameEntry::drawText,canvas,label,0);
    };
    draw(5,*game<Pixel *>(0x594058));
    draw(4,*game<Pixel *>(0x594008));
}
