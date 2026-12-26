namespace clipAndPath
{
using raster::Region;
using views::dispatch;
using views::invoke;
extern "C" int __fastcall LoadPuzzleAnimation(P s, void *, char *file, P member, P canvas, int x, int y,
                                              unsigned scale, int preload)
{
    P &data = at<P>(s, 0x1f), &decoder = at<P>(s, 0x23), &cached = at<P>(s, 0x2f);
    if (data)
        helpEvents::release(data);
    data = nullptr;
    s[0] = 0;
    at<P>(s, 0x27) = canvas;
    at<int>(s, 0x3) = x;
    at<int>(s, 0x7) = y;
    auto replace = [&]() {
        if (decoder)
            dispatch(decoder, 0, 1);
        decoder = helpEvents::allocate(1008);
        return decoder != nullptr;
    };
    if (member)
    {
        char *name = reinterpret_cast<char *>(s + 0x33);
        P handle = cached;
        cached = nullptr;
        if (!handle || _stricmp(file, name))
        {
            if (handle)
                invoke(gameEntry::closeStream, gameAbi::slot(gameSlot::packReader), handle);
            handle = invoke<P>(gameEntry::openGameArchive, gameAbi::slot(gameSlot::packReader), file, 0);
            if (!handle)
                return 0;
            strncpy_s(name, 128, file, _TRUNCATE);
        }
        unsigned char header[55]{};
        if (invoke<int>(0x49f5fe, gameAbi::slot(gameSlot::packReader), handle, member) < 0 ||
            invoke<int>(gameEntry::readStream, gameAbi::slot(gameSlot::packReader), handle, header, 55) < 0)
        {
            invoke(gameEntry::closeStream, gameAbi::slot(gameSlot::packReader), handle);
            return 0;
        }
        if (at<int>(header, 0x19) == at<int>(header, 0x1d) && !preload)
        {
            if (replace())
            {
                invoke(0x486029, decoder, handle, canvas, x, y, scale);
                if (at<P>(s, 0x2b))
                    at<P>(decoder, 0xa4) = at<P>(s, 0x2b);
                cached = handle;
            }
            else
                invoke(gameEntry::closeStream, gameAbi::slot(gameSlot::packReader), handle);
        }
        else
        {
            if (invoke<int>(gameEntry::readArchiveMember, gameAbi::slot(gameSlot::packReader), handle, member, &data) < 0)
            {
                invoke(gameEntry::closeStream, gameAbi::slot(gameSlot::packReader), handle);
                return 0;
            }
            if (replace())
                invoke(0x486633, decoder, canvas, data, x, y, scale);
            invoke(gameEntry::closeStream, gameAbi::slot(gameSlot::packReader), handle);
        }
    }
    else if (replace())
        invoke(0x485b50, decoder, file, canvas, x, y, scale);
    if (decoder)
    {
        at<int>(s, 0xb) = int((at<unsigned short>(decoder, 0xc) * scale) >> 8) + 1;
        at<int>(s, 0xf) = int((at<unsigned short>(decoder, 0xe) * scale) >> 8) + 1;
        s[0] = decoder[0x3ec];
        s[1] = 0;
    }
    return s[0];
}

extern "C" int __fastcall SaveAnimationBackground(P s, void *, int reuse)
{
    if (!s[0])
        return 0;
    s[1] = s[2] = 0;
    P &back = at<P>(s, 0x2b);
    if (!reuse)
    {
        int width = at<int>(s, 0xb), height = at<int>(s, 0xf);
        if (back && (at<int>(back, 0x8) != width || at<int>(back, 0xc) != height))
        {
            dispatch(back, 0x20, 1);
            back = nullptr;
        }
        P screen = itemResources::screen();
        if (!back)
            back = dispatch<P>(screen, 0x1c, width, height);
        if (!back)
            return 0;
        SelectCanvasRaster(back, nullptr, 0, -1);
        at<Region>(screen, 0x20) = at<Region>(screen, 0x30) =
            Region{0, 0, at<int>(screen, 0x8) - 1, at<int>(screen, 0xc) - 1};
        int x = at<int>(s, 0x3), y = at<int>(s, 0x7);
        CopyCanvasRegion(back, nullptr, 0, 0, at<P>(s, 0x27), Region{x, y, x + width, y + height});
    }
    if (back)
        at<P>(at<P>(s, 0x23), 0xa4) = back;
    s[1] = 1;
    return 1;
}

extern "C" void __fastcall DragPuzzlePath(P s, void *, int x, int y)
{
    P piece = at<P>(s, 0x544);
    if (!piece)
    {
        invoke(0x433c12, s, x, y);
        return;
    }
    x -= at<int>(s, 0x14);
    y -= at<int>(s, 0x18);
    if (abs(at<int>(piece, 0x18) - x) >= 9 || abs(at<int>(piece, 0x1c) - y) >= 9)
        s[0x121f] = 1;
    int &px = at<int>(s, 0x120f), &py = at<int>(s, 0x1213);
    int dx = x - px, dy = y - py, steps = std::max(abs(dx), abs(dy));
    if (!steps)
        return;
    int sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
    int fx = px * 256, fy = py * 256;
    auto allowed = [&](int a, int b) {
        return invoke<int>(0x473fbb, s, at<int>(s, 0x1217) + a, at<int>(s, 0x121b) + b) != 0;
    };
    // Sample every pixel along the major axis, trying both sides at a bend.
    for (int n = 0; n < steps; ++n)
    {
        fx += dx * 256 / steps;
        fy += dy * 256 / steps;
        int a = (fx + 128) / 256, b = (fy + 128) / 256;
        if (abs(a - px) > 1)
            a = px + sx;
        if (abs(b - py) > 1)
            b = py + sy;
        if (!allowed(a, b))
        {
            bool vertical = abs(dy) > abs(dx);
            int &minor = vertical ? a : b;
            int prior = vertical ? px : py, sign = vertical ? sx : sy;
            int alternate = minor == prior ? minor - sign : prior + (prior > minor ? 1 : -1);
            minor = minor == prior ? minor + sign : prior;
            if (!allowed(a, b))
            {
                if (!allowed(vertical ? alternate : a, vertical ? b : alternate))
                {
                    if (a != px || b != py)
                        invoke(gameEntry::positionGamePointer, puzzle::cursor(), px + at<int>(s, 0x14), py + at<int>(s, 0x18));
                    break;
                }
                minor = alternate;
            }
        }
        px = a;
        py = b;
        invoke(0x433c12, s, a + at<int>(s, 0x14), b + at<int>(s, 0x18));
    }
}

extern "C" void __fastcall ShowSolvedArtwork(P s, void *)
{
    invoke(gameEntry::runModalDialog, s);
    invoke(0x435e20, s);
    dispatch(s, 0x100);
    if ((*game<P>(0x5677f7) & 1) && at<int>(s, 0x120b))
    {
        if (at<P>(s, 0x10c8))
            at<int>(at<P>(s, 0x10c8), 0xcc) |= 8;
        for (int j = 0; j < at<int>(s, 0x119); ++j)
        {
            auto &box = at<Region>(s, 0x550 + j * 58);
            box.left += 1000;
            box.right += 1000;
        }
        alignas(4) unsigned char art[48]{};
        invoke(gameEntry::initArchivePicture, art, game<P>(0x53fe64), game<P>(0x53fe58), 0);
        P image = invoke<P>(gameEntry::tgaCanvas, art, 2, raster::state(itemResources::screen()).bits);
        if (image)
        {
            BlitCanvas(at<P>(s, 0x101), nullptr, 170, 146, image);
            dispatch(image, 0x20, 1);
        }
        invoke(gameEntry::destroyTga, art);
        controlPaint::Paint paint(nullptr);
        BlitCanvas(paint.canvas, nullptr, at<int>(s, 0x14), at<int>(s, 0x18), at<P>(s, 0x101));
        if (at<P>(s, 0x10c8))
            invoke(gameEntry::paintPuzzleReadout, at<P>(s, 0x10c8), paint.canvas, 3);
        game<void(__cdecl *)(int, int)>(gameEntry::waitPuzzleInput)(2000, 0);
    }
    invoke(0x47b6dd, s);
}

extern "C" void __fastcall NavigationTap(P s, void *, int timer)
{
    if (timer != 80)
    {
        invoke(0x406fc2, s, timer);
        return;
    }
    if (!at<int>(s, 0x14c))
        return;
    at<int>(s, 0x14c) = 0;
    gameUI::stopTimer(gameAbi::slot(gameSlot::windows), s, 80);
    const auto direction = controls::panelDirection(at<int>(s, 0x150));
    controls::moveScene(gameAbi::slot(gameSlot::scene), direction, controls::pointerSpeed(), false);
    at<int>(s, 0x150) = 0;
}

static void drawElapsed(P canvas, P font, int x, int y, int width, int seconds, bool compact)
{
    int time = std::max(0, seconds);
    char buffer[24];
    if (compact)
        std::snprintf(buffer, sizeof buffer, "%d:%02d", time/60%10, time%60);
    else
        std::snprintf(buffer, sizeof buffer, "%d:%02d:%02d", time/3600, time/60%60, time%60);
    invoke(gameEntry::copyBitmapText, canvas, x, y, buffer);
    int used = invoke<int>(gameEntry::bitmapTextWidth, font, buffer);
    if (used < width) {
        raster::state(canvas).filled = 1;
        actionIcons::rgb(canvas, 0, 0, 0);
        invoke(gameEntry::drawCanvasRectangle, canvas, x+used, y, x+width-1, y+at<short>(font,0x13)-int(compact));
    }
}

extern "C" void __fastcall DrawElapsedHours(P self, void *, P canvas, int x, int y, int seconds)
{
    drawElapsed(canvas, at<P>(self,0xc8), x, y, *game<int *>(0x563e20), seconds, false);
}

extern "C" void __fastcall DrawStatusBadge(P s, void *, int flags)
{
    P font = at<P>(s, 0x8c);
    int left = at<int>(s, 0xb2) + 10, width = invoke<int>(gameEntry::bitmapTextWidth, font, game<P>(0x5401c4)) + 4;
    controlPaint::Paint paint(nullptr);
    P canvas = paint.canvas, previous = raster::state(canvas).font;
    auto key = raster::state(canvas).key;
    raster::state(canvas).font = font;
    canvas[0x5e] &= 0xf7;
    SelectCanvasRaster(canvas, nullptr, canvas[0x5e] >> 4, -1);
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    auto background = [&]() {
        Pixel out{};
        return *at<Pixel *(__thiscall *)(P, Pixel *, unsigned)>(raster::state(canvas).methods, 0x2c)(
            canvas, &out, at<int>(s, 0x89) & 0xffffff);
    };
    raster::state(canvas).key = background();
    if (flags & 1)
    {
        actionIcons::rgb(canvas, 0, 148, 252);
        invoke(gameEntry::copyBitmapText, canvas, 0, 0, s + 0x94);
    }
    background();
    raster::state(canvas).filled = 1;
    invoke(gameEntry::drawCanvasRectangle, canvas, left - 3, 0, left + width - 1, int(at<unsigned short>(font, 0x13)) - 1);
    actionIcons::rgb(canvas, 255, 0, 0);
    drawElapsed(canvas, font, left, 0, width, at<int>(s,0x84), true);
    raster::state(canvas).font = previous;
    raster::state(canvas).key = key;
    controlPaint::enableTransparency(canvas);
}
} // namespace clipAndPath
