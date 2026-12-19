namespace roomPanels
{
using views::invoke;
constexpr unsigned controls[] = {0xbc, 0xb4, 0xb8, 0xc0};
constexpr unsigned secondary[] = {0xb8, 0xc0, 0xbc};
static bool blocked()
{
    return *game<P>(0x567735) || at<int>(gameAbi::slot(gameSlot::movies), 0x18);
}
static bool busy(P self) { return at<int>(at<P>(self, 0xc0), 0x108) != 0; }
static void setFocus(P panel, bool focused)
{
    int &state = at<int>(panel, 0x90);
    if (state == (focused ? 5 : 6)) state = focused ? 6 : 5;
}
}

extern "C" void __fastcall BeginRoomPan(P self, void *, int x, int y)
{
    using namespace roomPanels;
    if (!*game<P>(0x569630) || busy(self)) return;
    if (*game<int *>(0x53c7b8)) game<void(__cdecl *)()>(gameEntry::finishInventoryDrag)();
    if (blocked()) return;
    at<int>(self, 0x98) = 1;
    at<int>(self, 0x88) = x;
    at<int>(self, 0x8c) = y;
    bool large = at<int>(at<P>(puzzle::manager(), 0x1c), 0xc) == 600;
    at<int>(self, 0x90) = large ? 400 : 320;
    at<int>(self, 0x94) = large ? 300 : 240;
    for (auto off : roomPanels::controls) invoke(gameEntry::foldPane, at<P>(self, off), 0);
    for (auto off : roomPanels::controls) invoke(gameEntry::disableWindow, at<P>(self, off));
    invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
    LookCenter(puzzle::cursor(), nullptr, at<int>(self, 0x90), at<int>(self, 0x94));
}

extern "C" void __fastcall EndRoomPan(P self, void *, int, int)
{
    using namespace roomPanels;
    if (blocked() || !at<int>(self, 0x98)) return;
    invoke(0x4f8114, gameAbi::slot(gameSlot::scene));
    at<int>(self, 0x98) = 0;
    invoke(0x41edbe, self, at<int>(self, 0x88), at<int>(self, 0x8c), 1);
    invoke(gameEntry::positionGamePointer, puzzle::cursor(), at<int>(self, 0x88), at<int>(self, 0x8c));
    for (auto off : roomPanels::controls) invoke(gameEntry::enableWindow, at<P>(self, off));
    invoke(gameEntry::showGamePointer, puzzle::cursor());
}

extern "C" void __fastcall MoveRoomPointer(P self, void *, int x, int y)
{
    using namespace roomPanels;
    if (at<int>(self, 0x98)) {
        int button = GetSystemMetrics(SM_SWAPBUTTON) ? VK_LBUTTON : VK_RBUTTON;
        if (GetAsyncKeyState(button) & 0x8000) invoke(0x41da15, self, x, y);
        else at<gameAbi::Method<void,int,int>>(at<P>(self, 0), 0x48)(self, x, y);
        return;
    }
    if (*game<int *>(0x53c7b8)) game<void(__cdecl *)(int,int)>(0x43fd55)(x, y);
    else if (*game<P>(0x567735)) {
        P root = gameAbi::slot(gameSlot::rootView);
        P pane = at<P>(root, 0xb8);
        if (!(pane[0x2c] & 8)) {
            invoke(gameEntry::disableWindow, pane);
            if ((gameAbi::slot(gameSlot::script))[0x22]) {
                P control = at<P>(root, 0xb0);
                at<gameAbi::Method<void>>(at<P>(control, 0), 0xd0)(control);
            }
        }
        return;
    }
    if (*game<P>(0x569630) && !*game<P>(0x567735) &&
        invoke<int>(0x4838a6, *game<P *>(0x53e858)) && !busy(self) &&
        !at<int>(gameAbi::slot(gameSlot::movies), 0x18))
        invoke(0x41edbe, self, x, y, 1);
}

extern "C" void __fastcall FocusMainPanel(P self, void *)
{
    using namespace roomPanels;
    P main = at<P>(self, 0xb4);
    at<int>(main, 0xc) = 1;
    invoke(gameEntry::resumePanelTransition, main, 1, 1);
    setFocus(at<P>(self, 0xb4), true);
    for (unsigned off : {0xb8, 0xc0, 0xac, 0xbc}) {
        invoke(off == 0xac ? 0x477677 : gameEntry::foldPane, at<P>(self, off), 0);
        invoke(gameEntry::disableWindow, at<P>(self, off));
    }
}

extern "C" void __fastcall ResetRoomPanels(P self, void *)
{
    using namespace roomPanels;
    setFocus(at<P>(self, 0xb4), false);
    invoke(gameEntry::foldPane, at<P>(self, 0xb4), 1);
    at<int>(at<P>(self, 0xb4), 0xc) = 0;
    invoke(gameEntry::enableWindow, at<P>(self, 0xb4));
    for (unsigned off : {0xb8, 0xc0, 0xbc, 0xac}) setFocus(at<P>(self, off), false);
    invoke(gameEntry::disableWindow, at<P>(self, 0xac));
    bool hide = *game<P>(0x567735) != 0;
    if (!hide) {
        invoke(0x41e969, self, 0);
        invoke(0x47f93c, at<P>(self, 0xbc));
    }
    for (auto off : secondary) invoke(hide ? 0x407451 : 0x407491, at<P>(self, off), 0);
}

extern "C" void __fastcall ReadBrainLevels(P self, void *)
{
    P archive = gameAbi::slot(gameSlot::packReader);
    P file = views::invoke<P>(gameEntry::openGameArchive, archive, game<P>(0x53a7b0), 0);
    if (!file) return;
    for (int i = 0; i < 3; ++i) {
        P &level = at<P>(self, 0x4df + sizeof(P) * i);
        if (!level) level = views::allocate(0x1c204);
        if (!level) break;
        char member[] = "brainlv1.dat";
        member[7] += char(i);
        P buffer = level;
        views::invoke<int>(gameEntry::readArchiveMember, archive, file, member, &buffer);
    }
    views::invoke(gameEntry::closeStream, archive, file);
}

extern "C" void __fastcall NextAvailableChapter(P self, void *)
{
    int &next = *game<int *>(0x53faf4);
    P flags = game<P>(0x568a31);
    P chapters = game<P>(0x53fae0);
    for (int count = 0; count < 25; ++count) {
        if (unsigned(next) >= 25) next = 0;
        int index = next;
        next = (next + 1) % 25;
        if (!(flags[index] & 1)) continue;
        flags[index] = 5;
        *game<P>(0x569631) = 1;
        // Only ten two-byte records precede the rolling index.
        if (index >= 10) continue;
        int chapter = static_cast<signed char>(chapters[2 * index]);
        if (chapter < 0) continue;
        views::invoke(gameEntry::loadGameChapter, gameAbi::slot(gameSlot::chapter), chapter, int(chapters[2 * index + 1]), 1);
        views::invoke(gameEntry::endDialog, self, 0);
        break;
    }
}
