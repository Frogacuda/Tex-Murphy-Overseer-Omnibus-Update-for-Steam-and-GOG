extern "C" unsigned __stdcall MIDIStopAllSongs();
extern "C" unsigned __stdcall MIDIUnInitDriver(unsigned);
extern "C" void __fastcall StopCue(P, void *, int);

static void releaseScoreBuffer()
{
    P &song = *game<P *>(0x53a894);
    if (song) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(song);
    song = nullptr;
}

extern "C" int __cdecl ShutdownScore()
{
    auto &active = *game<unsigned short *>(0x53a88c);
    if (!active) return 0;
    active = 0;
    MIDIStopAllSongs();
    // The MIDI worker owns the stream, port and timer lifetime.
    auto &error = *game<unsigned *>(0x53a888);
    error = MIDIUnInitDriver(*game<unsigned short *>(0x563950));
    if (error) return 1;
    releaseScoreBuffer();
    return 0;
}

extern "C" int __cdecl PumpPanel()
{
    MSG message{};
    if (!PeekMessageA(&message, nullptr, 0, 0, PM_NOREMOVE))
    {
        PanelIdle(0);
        return 0;
    }
    int result = GetMessageA(&message, nullptr, 0, 0);
    if (result <= 0) return result ? 0 : int(message.wParam);
    TranslateMessage(&message);
    DispatchMessageA(&message);
    return 1;
}

extern "C" void __fastcall CancelOverlay(P self, void *)
{
    if (!at<int>(self, 0x10c) || !at<int>(self, 0x108))
    {
        views::invoke(0x4bf781, self);
        return;
    }
    auto owner = game<P *>(gameSlot::script);
    StopCue(gameAbi::slot(gameSlot::mixer), nullptr, at<int>(*owner, 0x98d));
    at<int>(*owner, 0x98d) = -1;
    views::invoke(0x426a87, *game<P *>(0x53b118), 1);
}

extern "C" void __fastcall DispatchScriptAction(P self, void *)
{
    const unsigned opcode = *at<P>(self, 0x14)++;
    // Each read advances the script. Keep the operand order explicit.
    const int first = views::invoke<unsigned short>(0x414451, self);
    const int second = views::invoke<unsigned short>(0x414451, self);
    views::invoke(0x4141b0, self, opcode, first, second);
}

extern "C" void __cdecl FreeViewResources()
{
    auto resources = game<P *>(gameSlot::resources);
    if (!*resources || !puzzle::manager()) return;
    views::invoke(0x4da52a, *resources, *game<P *>(0x53e860));
    views::invoke(0x4da52a, *resources, *game<P *>(0x53e864));
    views::invoke(0x4da5a2, *resources, 0);
    puzzle::dispose(views::invoke<P>(0x4c832d, puzzle::manager()));
}

extern "C" void __cdecl ExitSession()
{
    at<int>(at<P>(gameAbi::slot(gameSlot::rootView), 0xc0), 0x108) = 0;
    P manager = puzzle::manager();
    gameView::windows(manager).userExitKey = at<int>(manager, 0) = 1;
    *game<int *>(0x53e9f8) = 1;
    *game<int *>(0x53ea18) = 1;
    ShutdownScore();
    P channels = gameAbi::slot(gameSlot::mixer);
    if (at<int>(channels, 0xf4)) views::invoke(0x4f2984, channels);
    *game<int *>(0x564efc) = 0;
    game<void(__cdecl *)()>(0x461ca7)();
    game<void(__cdecl *)()>(0x4249a7)();
    std::exit(0);
}

extern "C" void __cdecl OpenGraphicsLibrary()
{
    P &library = *game<P *>(0x564f18);
    if (library) return;
    // Select by height so widescreen canvases use the same high-res art.
    const int height = raster::state(gameView::windows().screen).height;
    auto name = game<char *>(height == 480 ? 0x5406c0 : 0x5406cc);
    library = views::invoke<P>(gameEntry::openGameArchive, gameAbi::slot(gameSlot::packReader), name, 0);
}
