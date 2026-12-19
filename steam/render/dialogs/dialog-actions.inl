extern "C" void __fastcall RunPuzzleAction(P, void *, unsigned action, int first, int second)
{
    // 32 packed records, each with a function pointer and one flags byte.
    // Invalid scripts must not read past the end of the action table.
    if (action >= 32) return;
    P entry = game<P>(0x53a7d0) + action * 5;
    PuzzleModule(entry, first, second);
    if (!(entry[4] & 2)) game<void(__cdecl *)(int)>(0x41f130)(0);
    if (entry[4] & 1)
    {
        P root = gameAbi::slot(gameSlot::rootView);
        at<gameAbi::Method<void, int>>(at<P>(root, 0), 0x74)(root, 1);
    }
}

extern "C" int __cdecl NamedOptions(const char *name)
{
    alignas(4) unsigned char dialog[0x128]{};
    InitOptionsView(dialog, nullptr);
    std::snprintf(reinterpret_cast<char *>(dialog + 0x101), 32, "%s", name);
    FilmMenuModal(dialog);
    int result = at<int>(dialog, 0x121);
    views::invoke(0x42f250, dialog);
    return result;
}

extern "C" int __fastcall ChooseProfile(P self, void *)
{
    P input = views::invoke<P>(gameEntry::dialogItem, self, 2008);
    char name[33]{};
    views::invoke(0x4cf9c1, input, name, 32);
    name[31] = 0;
    if (!*name) return 0;
    int mode = NamedOptions(name);
    if (mode == -1) return 0;

    P profile = game<P>(gameSlot::profile);
    char filename[sizeof(name) + 4];
    std::snprintf(filename, sizeof(filename), "%s.plr", name);
    if (views::invoke<int>(0x491972, profile, filename, profile, 1))
        views::invoke(0x44654e, profile, name, mode);
    else if (profile[0x61] == mode)
        return 1;
    else
        profile[0x61] = static_cast<unsigned char>(mode);
    views::invoke<int>(0x491c7f, profile);
    return 1;
}

extern "C" void __fastcall ProfileClick(P self, void *, P widget, int event)
{
    const int id = at<int>(widget, 0x24);
    switch (id)
    {
    case 1:
        if (!ChooseProfile(self, nullptr)) return;
        views::invoke(0x4276f4, *game<P *>(0x53b118));
        for (unsigned offset : {0x21, 0x22, 0x25}) (gameAbi::slot(gameSlot::script))[offset] = 0;
        views::invoke(0x4781fe, at<P>(gameAbi::slot(gameSlot::rootView), 0xac), 0);
        views::invoke(0x42ec07, at<P>(gameAbi::slot(gameSlot::rootView), 0xb0), 0);
        [[fallthrough]];
    case 2:
        at<gameAbi::Method<void,int>>(at<P>(self, 0), 0xa8)(self, 1);
        views::invoke(gameEntry::endDialog, self, id == 1 ? 1 : 0);
        break;
    case 9:
        at<gameAbi::Method<void>>(at<P>(self, 0), 0x14)(self);
        break;
    case 2001:
        if (event == 500)
        {
            char name[256]{};
            int index = views::invoke<int>(gameEntry::currentSelection, widget);
            views::invoke<int>(0x4e53ad, widget, index, name);
            P input = views::invoke<P>(gameEntry::dialogItem, self, 2008);
            views::invoke(0x4cfa2f, input, name, 1);
        }
        break;
    case 2003:
        views::invoke(0x47ba28, self);
        break;
    }
}

extern "C" void __fastcall TravelClick(P self, void *, unsigned x, unsigned y)
{
    if (at<int>(self, 0x90) == 3)
    {
        views::invoke(gameEntry::resumePanelTransition, self, 1, 1);
        return;
    }
    views::invoke(0x43ae4a, self);
    P *map = game<P *>(0x53b118);
    if (!at<int>(self, 0x10c) || !views::invoke<int>(0x42705d, *map, x, y)) return;
    auto owner = game<P *>(gameSlot::script);
    StopCue(gameAbi::slot(gameSlot::mixer), nullptr, at<int>(*owner, 0x98d));
    at<int>(*owner, 0x98d) = -1;
    views::invoke(gameEntry::refreshTravelView, *map, 1, -1);
    views::invoke(0x426a87, *map, 0);
}

extern "C" int __fastcall WindowMessageDialog(P, void *, const char *text, const char *caption,
                                              unsigned flags)
{
    alignas(4) unsigned char dialog[0x118]{};
    P previous = at<P>(puzzle::manager(), 8);
    views::invoke<P>(gameEntry::initGameMessage, dialog, text, caption, flags);
    int result = views::invoke<int>(gameEntry::runModalDialog, dialog);
    if (previous) at<gameAbi::Method<void>>(at<P>(previous, 0), 0xac)(previous);
    views::invoke(0x4e61f8, dialog);
    return result;
}

extern "C" void __cdecl ReportFileError(int success, const char *file)
{
    if (success) return;
    P resources = gameAbi::slot(gameSlot::resources);
    char text[512];
    const char *format = views::invoke<char *>(gameEntry::lookupGameString, resources, 37);
    std::snprintf(text, sizeof(text), format, file);
    auto caption = views::invoke<char *>(gameEntry::lookupGameString, resources, 36);
    WindowMessageDialog(at<P>(puzzle::manager(), 4), nullptr, text, caption, 2);
}

extern "C" P __fastcall InitBriefing(P self, void *, unsigned id)
{
    views::invoke<P>(0x440340, self, id);
    at<P>(self, 0) = game<P>(0x52b690);
    std::memset(self + 0x4db, '0', 9);
    std::memset(self + 0x4e4, 0, 12);
    using Load = P(__cdecl *)(P, P);
    at<P>(self, 0x4f0) = game<Load>(gameEntry::loadPanelArt)(game<P>(0x53c52c), game<P>(0x53c520));
    views::invoke(0x44181e, self, game<P>(0x53c544), game<P>(0x53c538), 1, 0);
    return self;
}
