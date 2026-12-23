static void runConfigurationPages(P owner);

METHOD MenuSession(P owner)
try
{
    menu.draft = menu.saved;
    menu.midi = outputs::preference();
    refreshMonitors();
    controls::editor.begin(owner);
    runConfigurationPages(owner);
    if (display)
        menu.saved.apply(display->gpu);
    for (auto &image : sliderArt)
        if (image)
        {
            at<gameAbi::Method<void, int>>(at<P>(image, 0), 0x20)(image, 1);
            image = nullptr;
        }
    menu.draft = menu.saved;
    return 0;
}
OV_FAILURE(0)
static void applyGameSettings(P owner, int cancel);

METHOD MenuFinish(P owner, void *, int cancel)
try
{
    if (!cancel && display)
    {
        if (!tryDisplay(*display))
        {
            menu.draft = menu.saved;
            menuHelp(at<P>(gameAbi::slot(gameSlot::windows), 4), translation::ui("UI-Restored", "The previous display settings have been restored.", 240));
        }
        auto &p = menu.draft;
        if (p.classic != menu.saved.classic)
            menuHelp(at<P>(gameAbi::slot(gameSlot::windows), 4), translation::ui("UI-Restart", "Restart Overseer to apply the new aspect ratio.", 240));
        if (at<int>(owner, 0x70) && !outputs::save(menu.midi.c_str()))
            report("MIDI choice could not be saved");
        at<int>(config(), 0x191) = 3;
        at<int>(config(), 0x195) = 1;
        at<int>(config(), 0x199) = 100;
        at<int>(config(), 0x1a1) = 1;
        at<int>(config(), 0x17d) = 0;
    }
    if (!cancel && at<int>(config(), 0x85))
        at<int>(owner, 0x70) = 0;
    controls::editor.finish(owner,cancel!=0);
    applyGameSettings(owner, cancel);
    if (display)
    {
        menu.finish(cancel == 0, display->gpu);
        if (!cancel) overseer::requestSurround.store(menu.saved.surround);
    }
    return 0;
}
OV_FAILURE(0)
