P sliderArt[4]{};
void sliderImages()
{
    auto depth = raster::state(gameView::windows().screen).bits;
    for (int i = 0; i < 4; i++)
    {
        if (sliderArt[i])
            continue;
        char archive[] = "graphics.ls";
        char name[16];
        sprintf_s(name, "cfga%02d.gif", i + 1);
        alignas(8) unsigned char file[0x30]{};
        game<gameAbi::Method<P, char *, char *, int>>(gameEntry::initArchivePicture)(file, archive, name, 0);
        sliderArt[i] = game<gameAbi::Method<P, int, int>>(gameEntry::tgaCanvas)(file, 2, depth);
        game<gameAbi::Method<void>>(gameEntry::destroyTga)(file);
    }
}
void videoValues(P dialog)
{
    auto &p = menu.draft;
    std::vector<std::string> names;
    for (auto &m : monitors)
        names.push_back(std::to_string(names.size() + 1) + "  " + (m.name.empty() ? translation::ui("OV-1026-9", "Monitor", 32) : m.name));
    fillCombo(item(dialog, 2115), names, p.screen());
    if (auto slider = item(dialog, 2600))
        game<gameAbi::Method<void, int>>(0x4dc6e8)(slider, Presentation::maxGamma - p.gamma);
    if (display)
        p.apply(display->gpu);
}
void audioValues(P dialog)
{
    auto list = at<P>(dialog, 0x159);
    if (!list)
        return;
    auto devices = outputs::enumerate();
    // Keep stable device identities separate from localized list labels.
    menu.deviceNames.clear();
    for (const auto &device : devices) menu.deviceNames.push_back(device.name);
    int choice = outputs::choose(devices, menu.midi.c_str());
    game<gameAbi::Method<int, int>>(0x4e551d)(list, 1);
    auto add = game<int(__thiscall *)(P, const char *, int)>(gameEntry::addListRow);
    if (choice < 0)
    {
        add(list, translation::ui("UI-NoMidi", "No MIDI device available", 72), 0);
        disable(list);
        disable(at<P>(dialog, 0x155));
        disable(item(dialog, 2304));
    }
    else
    {
        for (auto &device : devices)
            add(list, device.port==outputs::recordedPort ?
                translation::ui("UI-Recorded", "HQ Remastered", 64) : device.name.c_str(), 0);
        game<gameAbi::Method<int, int>>(gameEntry::chooseRow)(list, choice);
    }
}
