namespace savedProfiles
{
static bool readProfile(P buffer)
{
    char file[37]{};
    std::snprintf(file, sizeof(file), "%.32s.plr", game<char *>(0x567631));
    return !views::invoke<int>(0x491972, game<P>(gameSlot::profile), file, buffer, 1);
}

static char *selection(P self)
{
    P name = profileItem(self, 2032);
    return at<gameAbi::Method<char *>>(at<P>(name, 0), 0xcc)(name);
}
}

extern "C" void __fastcall SetupSavedProfiles(P self, void *)
{
    using views::invoke;
    using savedProfiles::profileItem;
    P canvas = gameView::windows().screen;
    auto bounds = at<raster::Region>(self, 0x14);
    int x = (raster::state(canvas).width - std::abs(bounds.right - bounds.left) - 1) / 2;
    int y = (raster::state(canvas).height - std::abs(bounds.bottom - bounds.top) - 1) / 2;
    at<gameAbi::Method<void, int, int>>(at<P>(self, 0), 0xbc)(self, x, y);
    P extra = profileItem(self, 2041);
    at<gameAbi::Method<void>>(at<P>(extra, 0), 0xd4)(extra);
    at<gameAbi::Method<void, int>>(at<P>(extra, 0), 0xa8)(extra, 1);
    gameUI::disableWindow(extra);
    P combo = profileItem(self, 2001);
    ListProfiles(game<P>(gameSlot::profile), nullptr, nullptr, combo);
    int index = invoke<int>(0x4e07f9, combo, game<P>(0x567631));
    if (index != -1) invoke(0x4e078d, combo, index);
    invoke(0x46da28, self);
    invoke(0x46ca2f, at<P>(self, 0x101));
    at<gameAbi::Method<void>>(at<P>(self, 0), 0xac)(self);
    at<gameAbi::Method<void>>(at<P>(self, 0), 0xa4)(self);
    gameUI::setFocusCapture(puzzle::manager(), self, 1);
    invoke(0x46c666, at<P>(self, 0x101));
    gameUI::setFocusCapture(puzzle::manager(), P{}, 0);
    P list = profileItem(self, 2002);
    at<gameAbi::Method<void>>(at<P>(list, 0), 0xb4)(list);
    at<gameAbi::Method<void>>(at<P>(self, 0), 0xac)(self);
}

// Disabled control 2041 probes the profile but never commits a scene.
extern "C" void __fastcall InspectSavedProfile(P self, void *)
{
    unsigned char profile[256]{};
    if (savedProfiles::readProfile(profile)) savedProfiles::selection(self);
}

extern "C" void __fastcall LoadSavedProfile(P self, void *)
{
    using views::invoke;
    P state = game<P>(gameSlot::profile);
    char *file = savedProfiles::selection(self);
    if (!file) {
        std::memcpy(state, self + 0x105, 256);
        gameUI::endDialog(self, 0);
        return;
    }
    unsigned char profile[256]{}, header[256]{};
    if (!savedProfiles::readProfile(profile) || ReadScene(state, nullptr, file, header, 3)) return;
    std::memcpy(state, profile, sizeof(profile));
    *game<P>(0x5677f8) = header[0xde];
    if (state[0x61] != header[0xde]) {
        state[0x61] = header[0xde];
        invoke(0x491c7f, state);
    }
    invoke(0x4276f4, *game<P *>(0x53b118));
    P input = gameAbi::slot(gameSlot::script);
    input[0x21] = input[0x22] = input[0x25] = 0;
    P root = gameAbi::slot(gameSlot::rootView);
    invoke(0x4781fe, at<P>(root, 0xac), 0);
    invoke(0x42ec07, at<P>(root, 0xb0), 0);
    invoke(0x468693, *game<P *>(0x53f578), 0);
    invoke(gameEntry::refreshInventorySlots, *game<P *>(0x53f578), 0);
    at<gameAbi::Method<void>>(at<P>(self, 0), 0xac)(self);
    invoke(gameEntry::showChapterArtwork, root, 0);
    if (state[0x105])
        invoke(gameEntry::loadGameChapter, gameAbi::slot(gameSlot::chapter), int(at<unsigned short>(state, 0x103)),
               int(at<unsigned short>(state, 0x109)), 0);
    else
        invoke(0x483563, *game<P *>(0x53e858), int(at<unsigned short>(state, 0x100)), 0, 0);
    at<gameAbi::Method<void, int>>(at<P>(self, 0), 0xa8)(self, 0);
    if (!state[0x105]) {
        P view=gameAbi::slot(gameSlot::scene);
        diagnostics::log("Loaded room %d: eye %.3f, standing %.3f, floor %.3f, pitch %.2f, modern %d",
            int(at<unsigned short>(state,0x100)),at<float>(view,0x92c),at<float>(view,0x944),
            at<float>(view,0x940),at<float>(view,0x938),int(controls::current().modern));
        controls::pause.traceUntil=timeGetTime()+3000;
    }
    gameUI::endDialog(self, 1);
}
