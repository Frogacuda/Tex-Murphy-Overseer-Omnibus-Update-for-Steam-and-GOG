extern "C" void __fastcall PaintBrainIndicator(P self, void *, int flush, int frame)
{
    using views::invoke;
    P manager = puzzle::manager();
    P indicator = at<P>(self, 0x1b9);
    if (at<int>(at<P>(manager, 0x1c), 12) == 600) {
        P canvas = invoke<P>(gameEntry::beginWindowPaint, manager, P{});
        invoke(gameEntry::paintPuzzleReadout, indicator, canvas, frame);
        invoke(gameEntry::finishWindowPaint, manager);
    } else {
        invoke(0x412579, self);
        views::dispatch(self, 0xf0, at<raster::Region>(indicator, 0x14));
        invoke(gameEntry::paintPuzzleReadout, indicator, at<P>(self, 0x101), frame);
        invoke(0x412445, self);
        if (flush) views::dispatch(self, 0xf4);
    }
}

extern "C" void __fastcall PaintBrainMeter(P self, void *)
{
    views::invoke(0x412579, self);
    views::dispatch(self, 0xf0, raster::Region{32, 314, 76, 458});
    P canvas = at<P>(self, 0x101);
    at<int>(canvas, 0x58) = 1;
    int amount = at<int>(self, 0x4ec);
    if (amount < 145) {
        actionIcons::rgb(canvas, 0, 0, 0);
        views::invoke(gameEntry::drawCanvasRectangle, canvas, 32, 314, 76, 458 - amount);
    }
    if (amount) {
        if (amount > 90) actionIcons::rgb(canvas, 0, 192, 0);
        else if (amount > 50) actionIcons::rgb(canvas, 255, 255, 0);
        else actionIcons::rgb(canvas, 255, 0, 0);
        views::invoke(gameEntry::drawCanvasRectangle, canvas, 32, 459 - amount, 76, 458);
    }
    views::invoke(0x412445, self);
}

extern "C" P __fastcall AddBrainActor(P self, void *, int spawn)
{
    int &count = at<int>(self, 0x5b4);
    if (count >= 15) return nullptr;
    auto random = game<int(__cdecl *)()>(0x518c50);
    for (int i = 0; i < 15; ++i) {
        P actor = self + 0x5b8 + i * 96;
        if (actor[0x5f] & 1) continue;
        if (spawn == -1) spawn = 1 + random() % 43;
        if (unsigned(spawn) >= 44) return nullptr;
        P point = game<P>(0x53a6c0) + spawn * 5;
        memset(actor, 0, 96);
        at<int>(actor, 0) = i;
        at<int>(actor, 4) = at<short>(point, 0);
        at<int>(actor, 8) = at<short>(point, 2);
        actor[0x19] = point[4];
        at<int>(actor, 0x15) = (random() & 3) + 2;
        at<int>(actor, 0x1a) = 20000;
        at<int>(actor, 0x56) = at<int>(actor, 0x5a) = -1;
        actor[0x5f] = 3;
        ++count;
        return actor;
    }
    return nullptr;
}

extern "C" void __fastcall BrainPointer(P self, void *, int x, int y)
{
    x -= at<int>(self, 0x14);
    y -= at<int>(self, 0x18);
    int &px = at<int>(self, 0x574), &py = at<int>(self, 0x578);
    BrainMove(self, nullptr, &px, &py, &at<int>(self, 0x4db), reinterpret_cast<char *>(self + 0x4eb), x, y);
    views::invoke(0x41084e, self);
    if (px != x || py != y) {
        views::invoke(gameEntry::positionGamePointer, puzzle::cursor(), px + at<int>(self, 0x14), py + at<int>(self, 0x18));
        views::invoke(0x4c7eef, puzzle::manager(), self);
    }
}

namespace brainEvents
{
static void spawnWave(P self)
{
    int &delay = at<int>(self, 0x568);
    if (--delay) return;
    if (at<int>(self, 0x4db) == -1) {
        delay = 190;
        return;
    }
    if (self[0x533]) {
        *game<short *>(0x53a6c0) = short(at<int>(self, 0x534));
        *game<short *>(0x53a6c2) = short(at<int>(self, 0x538));
        if (P actor = AddBrainActor(self, nullptr, 0)) {
            actor[0x5f] |= 8;
            at<int>(actor, 0x1a) = 30000;
            at<int>(actor, 0x1e) = at<int>(self, 0x53c);
            at<int>(actor, 0x22) = -1;
        }
        self[0x533] = 0;
    }
    int &target = at<int>(self, 0x564);
    for (int i = at<int>(self, 0x5b4); i <= target; ++i)
        if (!AddBrainActor(self, nullptr, -1)) break;
    target = std::min(15, target + 1);
    delay = at<int>(self, 0x56c);
}

static void tick(P self)
{
    auto advance = [](int &frame, int limit) { if (++frame >= limit) frame = 0; };
    advance(at<int>(self, 0x51b), 7);
    advance(at<int>(self, 0xb70), 7);
    for (int i = 0; i < 15; ++i) {
        P actor = self + 0x5b8 + i * 96;
        if (!(actor[0x5f] & 1)) continue;
        advance(at<int>(actor, 0x11), 10);
        if ((at<int>(actor, 0x1a) -= 52) <= 0) actor[0x5f] |= 4;
    }
    spawnWave(self);
    if (!(self[0x24a] & 1) && !--at<int>(self, 0x5b0)) {
        if ((self[0x249] | self[0x24a]) & 2) AddBrainActor(self, nullptr, -1);
        else {
            AddBrainActor(self, nullptr, 1);
            AddBrainActor(self, nullptr, 18);
            views::invoke(gameEntry::speechInstructions, self, 73, 37, 0);
            self[0x24a] = 2;
        }
        at<int>(self, 0x5b0) = 190;
    }
    int previous = at<int>(self, 0x4ec);
    views::invoke(0x412ce4, self);
    if (at<int>(self, 0x4ec) != previous) PaintBrainMeter(self, nullptr);
    views::invoke(0x410c4a, self);
}
}

extern "C" void __fastcall BrainTimer(P self, void *, int timer)
{
    views::invoke(0x441d75, self, timer);
    if (timer == 1) brainEvents::tick(self);
    else if (timer == 2) {
        if (self[0x24a] != 1) {
            int &amount = at<int>(self, 0x4ec);
            if (amount) --amount;
            PaintBrainMeter(self, nullptr);
        }
        views::invoke(0x4119f6, self, at<int>(self, 0x574), at<int>(self, 0x578), 3);
    } else if (timer == 101) {
        P indicator = at<P>(self, 0x1b9);
        if (indicator && !(indicator[0xcc] & 8)) {
            ++at<int>(indicator, 0xe0);
            PaintBrainIndicator(self, nullptr, 0, 0);
        }
    }
    views::dispatch(self, 0xf4);
}
