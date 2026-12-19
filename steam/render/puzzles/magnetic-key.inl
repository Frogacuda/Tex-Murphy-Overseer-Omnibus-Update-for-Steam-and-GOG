namespace magneticKey
{
constexpr raster::Region strip{131, 0, 491, 479};
static void present(P self)
{
    P screen = views::invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), P{});
    CopyCanvasRegion(screen, nullptr, at<int>(self, 0x14) + strip.left,
                     at<int>(self, 0x18), at<P>(self, 0x105), strip);
    views::invoke(gameEntry::finishWindowPaint, puzzle::manager());
}
}

extern "C" void __fastcall DrawMagneticPattern(P self, void *, int pattern, int refresh)
{
    int &active = at<int>(self, 0x152b);
    if (pattern == active || pattern < -1 || pattern > 2) return;
    active = pattern;
    P board = at<P>(self, 0x105);
    CopyCanvasRegion(board, nullptr, magneticKey::strip.left, 0, at<P>(self, 0x101), magneticKey::strip);
    if (pattern != -1) {
        const auto tiles = game<signed char *>(0x53f9f0) + 24 * pattern;
        const auto xy = game<short *>(0x53fa38);
        for (int i = 0; i < 24; ++i)
            if (tiles[i] != -1)
                views::invoke(0x46e746, self, board, int(xy[i*2]), int(xy[i*2+1]), int(tiles[i]));
    }
    if (refresh) magneticKey::present(self);
}

extern "C" void __fastcall ShowMagneticSequence(P self, void *)
{
    using views::invoke;
    P pointer = at<P>(puzzle::manager(), 0xd4);
    invoke(gameEntry::hidePointerView, pointer, 1);
    for (int pattern = 0; pattern < 3; ++pattern) {
        DrawMagneticPattern(self, nullptr, pattern, 1);
        game<void(__cdecl *)(int, int)>(gameEntry::waitPuzzleInput)(1000, 0);
    }
    DrawMagneticPattern(self, nullptr, -1, 1);
    if (!(self[0x11fd] & 1)) {
        invoke(gameEntry::playPuzzleNarration, self, 96, 8, 1);
        self[0x11fd] |= 1;
    }
    invoke(gameEntry::showGamePointer, pointer);
}

extern "C" void __fastcall OpenMagneticKey(P self, void *)
{
    using views::invoke;
    invoke(gameEntry::initializeBoardPieces, self);
    invoke(0x431c7b, self, at<raster::Region>(self, 0x550));
    P manager = gameAbi::slot(gameSlot::packReader);
    if (auto file = OpenGameArchive(manager, nullptr, "jigsaw.ls", 0)) {
        P pattern = self + 0x120b;
        ReadArchiveMember(manager, nullptr, file, "magkey.pat", &pattern);
        CloseArchive(manager, nullptr, file);
    }
    P screen = invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), P{});
    screen[0x5e] |= 8;
    SelectCanvasRaster(screen, nullptr, screen[0x5e] >> 4, -1);
    using Pack = Pixel *(__thiscall *)(P, Pixel *, int, int, int);
    Pixel key{};
    at<Pixel>(screen, 0xd4) = *at<Pack>(at<P>(screen, 0), 0x28)(screen, &key, 252, 0, 252);
    BlitCanvas(screen, nullptr, at<int>(self, 0x14), at<int>(self, 0x18), at<P>(self, 0x105));
    at<gameAbi::Method<void>>(at<P>(self, 0), 0xf0)(self);
    invoke(gameEntry::finishWindowPaint, puzzle::manager());
    ShowMagneticSequence(self, nullptr);
    at<int>(self, 0x1533) = 5;
}

extern "C" void __fastcall TickMagneticKey(P self, void *, int timer)
{
    using views::invoke;
    invoke(0x433e87, self, timer);
    int &delay = at<int>(self, 0x1533);
    if (delay == -1 || timer != 101 || --delay > 0) return;
    if (self[0x10cc]) invoke(gameEntry::showBoardStatus, self, 0);
    invoke(0x434dc4, self, at<raster::Region>(self, 0x550));
    if (at<int>(self, 0x152b) != -1) {
        DrawMagneticPattern(self, nullptr, -1, 0);
        delay = 5;
    } else {
        int &next = at<int>(self, 0x152f);
        DrawMagneticPattern(self, nullptr, next++, 0);
        delay = 1;
        if (next > 2) next = 0;
    }
    invoke(0x431c7b, self, at<raster::Region>(self, 0x550));
    invoke(0x434ad0, self, self + 0x548);
    if (P overlay = at<P>(self, 0x10c8))
        if (!at<int>(self, 0x18)) invoke(gameEntry::paintPuzzleReadout, overlay, at<P>(self, 0x105), 3);
    magneticKey::present(self);
}
