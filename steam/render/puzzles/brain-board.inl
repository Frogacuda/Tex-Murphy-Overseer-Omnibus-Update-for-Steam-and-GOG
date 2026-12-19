extern "C" void __fastcall AdvanceBrainActor(P self, void *, P actor)
{
    auto random = game<int(__cdecl *)()>(0x518c50);
    auto attempt = [&](int turn) {
        int heading = (actor[0x19] + turn) & 7;
        POINT delta = game<POINT *>(0x53a680)[heading];
        int x = at<int>(actor, 4) + delta.x;
        int y = at<int>(actor, 8) + delta.y;
        if (!views::invoke<int>(0x413135, self, x, y, actor + 12, actor + 16)) return false;
        at<int>(actor, 4) = x;
        at<int>(actor, 8) = y;
        actor[0x19] = static_cast<unsigned char>(heading);
        return true;
    };
    for (int step = 0; step < at<int>(actor, 0x15); ++step) {
        bool moved = false;
        // Try straight ahead, then both sides in random order. Reversing is optional.
        for (int angle = 0; angle <= 4; ++angle) {
            if (angle == 4 && (random() & 15) < 5) continue;
            int turn = random() & 1 ? angle : -angle;
            if (attempt(turn) || (angle && angle != 4 && attempt(-turn))) {
                moved = true;
                break;
            }
        }
        if (!moved || at<int>(actor, 12) == -1) {
            actor[0x5f] |= 4;
            return;
        }
    }
}

extern "C" void __fastcall StartBrainPuzzle(P self, void *)
{
    using views::invoke;
    using raster::Region;
    invoke(gameEntry::startPatternDialog, self);
    P button = invoke<P>(gameEntry::dialogItem, self, 1);
    P strip = at<P>(button, 0x8c);
    int height = at<int>(strip, 12);
    int count = std::max(1, at<int>(button, 0xc7));
    int x = at<int>(self, 0x14), y = at<int>(self, 0x18);
    P canvas = at<P>(self, 0x101);
    Region last{0, height - height / count, at<int>(strip, 8) - 1, height - 1};
    CopyCanvasRegion(canvas, nullptr, at<int>(button, 0x14) - x, at<int>(button, 0x18) - y, strip, last);
    auto sheet = [&](unsigned source, unsigned image, unsigned bounds, int frames) {
        P art = at<P>(self, image) = at<P>(self, source);
        at<Region>(self, bounds) = {0, 0, at<int>(art, 8) - 1, at<int>(art, 12) / frames - 1};
    };
    sheet(0x139, 0x4f3, 0x4f7, 8);
    sheet(0x141, 0x507, 0x50b, 7);
    sheet(0x149, 0xb58, 0xb60, 7);
    sheet(0x151, 0x598, 0x5a0, 10);
    Region backing = at<Region>(self, 0x5a0);
    backing.bottom = 15 * backing.height() - 1;
    at<P>(self, 0x59c) = invoke<P>(gameEntry::extractCanvasRegion, canvas, backing);

    invoke(0x4d4eb4, puzzle::cursor(), Region{x + 15, y + 15, x + 625, y + 465});
    invoke(gameEntry::positionGamePointer, puzzle::cursor(), x + 600, y + 400);
    at<int>(self, 0x574) = 600;
    at<int>(self, 0x578) = 400;
    invoke(0x4c801f, puzzle::manager(), self, 1, 52);
    invoke(0x4c801f, puzzle::manager(), self, 2, 3000);
    at<int>(self, 0x5b0) = 190;
    at<int>(self, 0x568) = at<int>(self, 0x56c);
    invoke(0x4116dc, self, 2);
    if (P indicator = at<P>(self, 0x1b9)) {
        invoke(0x4c11eb, indicator);
        indicator[0xcc] |= 8;
    }
    if (!(self[0x249] & 1)) {
        views::dispatch(self, 0xa4);
        int savedX{}, savedY{};
        invoke(gameEntry::readCursorPosition, puzzle::cursor(), &savedX, &savedY);
        invoke(gameEntry::speechInstructions, self, 73, 36, 1);
        self[0x24a] = 1;
        game<void(__cdecl *)(int,int)>(gameEntry::waitPuzzleInput)(100, 0);
        invoke(gameEntry::positionGamePointer, puzzle::cursor(), savedX, savedY);
    }
    if (P indicator = at<P>(self, 0x1b9)) indicator[0xcc] &= ~8;
}
