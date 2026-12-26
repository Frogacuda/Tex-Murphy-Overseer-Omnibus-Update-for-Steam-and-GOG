namespace panelCommands
{
// Help clips have a title without an extension. Panel commands already
// supply a complete resource name. Both temporarily cover the same canvas.
static void playClip(const char *name, int volume, bool opening, bool help)
{
    using views::invoke;
    if (!name || !*name) return;
    StoreResumeSlot(game<P>(gameSlot::profile), nullptr);
    char path[MAX_PATH + 16]{};
    int length = std::snprintf(path, sizeof path, "%s%s", installedMedia::data, name);
    if (length < 0 || size_t(length) >= sizeof path) return;
    if (help) {
        if (size_t(length) + 3 > sizeof path) return;
        memcpy(path + length, ".*", 3);
        WIN32_FIND_DATAA file{};
        HANDLE search = FindFirstFileA(path, &file);
        if (search == INVALID_HANDLE_VALUE) return;
        FindClose(search);
        const char *ext = std::strrchr(file.cFileName, '.');
        if (!ext || std::strlen(ext) >= sizeof path - length) return;
        strcpy_s(path + length, sizeof path - length, ext);
    }

    P manager = puzzle::manager();
    P screen = gameView::windows(manager).screen;
    raster::Region bounds{0, 0, at<int>(screen, 8), at<int>(screen, 12)};
    P canvas = invoke<P>(gameEntry::beginWindowPaint, manager, gameView::windows(manager).root);
    P snapshot = invoke<P>(gameEntry::extractCanvasRegion, canvas, bounds);
    invoke(gameEntry::finishWindowPaint, manager);

    invoke(0x496d82, gameAbi::slot(gameSlot::movies), path, volume, int(opening), int(help));
    invoke(gameEntry::closeMovie, gameAbi::slot(gameSlot::movies), 0);

    canvas = invoke<P>(gameEntry::beginWindowPaint, manager, gameView::windows(manager).root);
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    canvas[0x5e] &= ~8;
    SelectCanvasRaster(canvas, nullptr, canvas[0x5e] >> 4, -1);
    if (snapshot) BlitCanvas(canvas, nullptr, 0, 0, snapshot);
    invoke(gameEntry::finishWindowPaint, manager);
    puzzle::dispose(snapshot);
}

static void movie(bool opening)
{
    playClip(game<const char *>(opening ? 0x53932c : 0x539338), 0, opening, false);
    finish();
}
}

extern "C" void __cdecl PlayPanelOpening(P) { panelCommands::movie(true); }
extern "C" void __cdecl PlayPanelClosing(P) { panelCommands::movie(false); }

extern "C" void __fastcall ChoosePanelCommand(P self, void *, P sender, int)
{
    using views::invoke;
    P *scene = game<P *>(gameSlot::script);
    StopCue(gameAbi::slot(gameSlot::mixer), nullptr, at<int>(*scene, 0x98d));
    at<int>(*scene, 0x98d) = -1;
    int id = at<int>(sender, 0x24);
    switch (id) {
    case 0: PanelLoadGame(self, nullptr); break;
    case 1: PanelSaveGame(self, nullptr); break;
    case 2: case 3: case 6:
        invoke(gameEntry::foldPane, self, 1);
        if (id == 6) {
            invoke(gameEntry::showHelpRecord, gameAbi::slot(gameSlot::helpHistory), self, 30);
            panelCommands::finish();
        } else panelCommands::movie(id == 3);
        if (at<int>(self, 0x90) == 6) invoke(gameEntry::resumePanelTransition, self, 1, 1);
        break;
    case 4: invoke(0x408f57, self); break;
    case 5: PanelConfigure(self, nullptr); break;
    case 7: PanelQuit(self, nullptr); break;
    case 8: PanelNewGame(self, nullptr); break;
    case 9:
        invoke(gameEntry::foldPane, self, 1);
        game<void(__cdecl *)()>(0x49c8d8)();
        break;
    }
}
