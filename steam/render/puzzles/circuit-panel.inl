extern "C" P __fastcall InitAlphabetPanel(P self, void *)
{
    using views::invoke;
    puzzle::initPattern(self, 8, 0x52da48);
    at<P>(self, 0x4e3) = self;
    at<int>(self, 12) = 0;
    P canvas = at<P>(self, 0x4db) =
        game<P(__cdecl *)(P,P)>(gameEntry::loadPanelArt)(game<P>(0x540448), game<P>(0x54043c));
    if (!canvas) {
        self[0x4da] = 1;
        return self;
    }
    auto &flags = at<unsigned short>(canvas, 0x5e);
    flags |= 8;
    invoke<int>(gameEntry::selectCanvasRaster, canvas, (flags >> 4) & 15, -1);
    unsigned key{};
    using Map = unsigned *(__thiscall *)(P, unsigned *, int, int, int);
    auto map = at<Map>(at<P>(canvas, 0), 0x28);
    at<unsigned>(canvas, 0xd4) = *map(canvas, &key, 252, 0, 252);
    P font = at<P>(self, 0x4df) = invoke<P>(gameEntry::readSmoothFont, gameAbi::slot(gameSlot::resources),
                                           game<P>(0x540460), game<P>(0x540454));
    invoke(gameEntry::customizeDialog, self, canvas, 0, font, 8, 16, 0, 0, 640, 480);
    memset(self + 0x4e7, 0, 25);
    constexpr int layout[] = {0, 15, 8, 3, 20, 32, 45};
    memcpy(self + 0x500, layout, sizeof(layout));
    return self;
}

namespace circuit
{
constexpr int tickMs = 100;
constexpr int interval = 300; // tenths of a second, also used in save files
static int &remaining(P self) { return at<int>(self, 0x1a1b); }
static int &pending(P self) { return at<int>(self, 0x1a1f); }
static P timer(P self) { return at<P>(self, 0x1a27); }
static void cue(P self, int id)
{
    if (id < 0) return;
    views::invoke(gameEntry::playPuzzleNarration, self, 62, id, 0);
    self[0x11fe] = 2;
}
}

extern "C" P __fastcall InitCircuitPanel(P self, void *)
{
    puzzle::initBoard(self, 2, 0x52ccb8);
    at<RECT>(self, 0x150b) = {159, 86, 474, 401};
    at<int>(self, 0x1a0f) = at<int>(self, 0x1a13) = at<int>(self, 0x1a17) = 0;
    at<int>(self, 0x19ff) = at<int>(self, 0x1a03) = 100;
    circuit::pending(self) = -1;
    P storage = views::allocate(0xb6);
    P timer = at<P>(self, 0x1a27) = storage ? InitLabelWindow(storage, nullptr, self, 5000) : nullptr;
    if (!timer) {
        self[0x120a] = 1;
        return self;
    }
    at<int>(timer, 0x84) = *game<P>(0x567691) ? 120 : 300;
    if (at<int>(at<P>(puzzle::manager(), 0x1c), 12) == 480)
        at<int>(self, 0x10bc) = at<short>(at<P>(timer, 0x8c), 0x13);
    return self;
}

extern "C" void __fastcall CloseCircuitPanel(P self, void *)
{
    at<P>(self, 0) = game<P>(0x52ccb8);
    puzzle::dispose(circuit::timer(self), 0x9c);
    if (*game<P>(0x56798a)) {
        views::invoke(0x4c7f95, puzzle::manager(), self, -1);
        views::invoke(0x446eba, game<P>(gameSlot::profile));
        if (!*game<P>(0x5677c9)) {
            *game<short *>(0x567753) = circuit::interval;
            *game<P>(0x5677c9) = 1;
            ++*game<unsigned *>(0x569247);
        }
        *game<unsigned short *>(0x567793) = static_cast<unsigned short>(circuit::remaining(self));
    }
    FinishScenePanel(self, nullptr);
}

extern "C" void __fastcall StartCircuitPanel(P self, void *)
{
    using views::invoke;
    invoke(gameEntry::initializeBoardPieces, self);
    for (int offset : {0x550, 0x5fe}) {
        RECT &rect = at<RECT>(self, offset);
        if (rect.left < 1000) {
            rect.left += 1000;
            rect.right += 1000;
        }
    }
    P data = nullptr;
    puzzle::Bank bank;
    P archive = gameAbi::slot(gameSlot::packReader);
    P file = invoke<P>(gameEntry::openGameArchive, archive, game<P>(0x53fba0), 0);
    int length = file ? invoke<int>(gameEntry::readArchiveMember, archive, file, game<P>(0x53fbac), &data) : -1;
    if (file) invoke(gameEntry::closeStream, archive, file);
    if (length < 256 || !data) {
        if (data) bank.free(data);
        invoke(gameEntry::endDialog, self, 0);
        return;
    }
    for (int i = 0; i < 256; ++i)
        at<unsigned short>(self, 0x120c + i * 3) = data[i];
    bank.free(data);
    invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
    at<gameAbi::Method<void>>(at<P>(self, 0), 0xa4)(self);
    invoke(0x47643c, self);
    if (!(self[0x11fd] & 1)) {
        invoke(gameEntry::playPuzzleNarration, self, 96, 6, 1);
        self[0x11fd] |= 1;
    }
    invoke(gameEntry::showGamePointer, puzzle::cursor());
    P timer = circuit::timer(self);
    if (at<int>(self, 0x1a17) == 2) {
        *game<P>(0x5677f7) = 1;
        timer[0x88] |= 2;
        invoke(gameEntry::endDialog, self, 0);
        return;
    }
    invoke(0x4801cf, timer);
    if (*game<P>(0x56798a)) {
        invoke<int>(0x4c801f, puzzle::manager(), self, 0, circuit::tickMs);
        circuit::remaining(self) = *game<unsigned short *>(0x567793);
    }
}

extern "C" void __fastcall RunCircuitPanel(P self, void *)
{
    using views::invoke;
    invoke<int>(gameEntry::runModalDialog, self);
    for (unsigned off : {0x1a27, 0x10c8})
        if (P timer = at<P>(self, off)) invoke(0x4c7fc3, puzzle::manager(), timer, 0);
    if (at<int>(self, 0x1a17) == 2) *game<P>(0x5677f7) = 1;
    invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
    if (*game<P>(0x5677f7) == 1) {
        invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), P{});
        invoke(0x474b90, self, 38, 0x00ff00);
        invoke(gameEntry::finishWindowPaint, puzzle::manager());
    }
    if (self[0x11fe])
        while (overseer::puzzleCueActive(gameAbi::slot(gameSlot::mixer), at<int>(self, 0x11f9)))
            InstructionClock();
    invoke(gameEntry::showGamePointer, puzzle::cursor());
    invoke(0x435e20, self);
    at<gameAbi::Method<void>>(at<P>(self, 0), 0x100)(self);
}

extern "C" void __fastcall TickCircuitPanel(P self, void *, unsigned event)
{
    using namespace circuit;
    views::invoke(0x433e87, self, event);
    if ((*game<P>(0x5677f7) & 1) || event) return;
    if (--remaining(self) > 0) {
        if (!self[0x11fe] && pending(self) >= 0) {
            cue(self, pending(self));
            pending(self) = -1;
        }
        return;
    }
    remaining(self) = interval;
    int round = ++*game<P>(0x567998);
    if (round >= 10) {
        views::invoke(gameEntry::endDialog, self, 0);
        return;
    }
    auto pair = game<signed char *>(0x53fb88) + 2 * round;
    cue(self, pair[0]);
    pending(self) = pair[1];
}
