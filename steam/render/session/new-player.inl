extern "C" int __cdecl StartPlayerProfile()
{
    using views::invoke;
    alignas(4) unsigned char dialog[0x124]{};
    InitFixedDialog(dialog, nullptr);
    game<void(__cdecl *)()>(0x40921f)();
    bool accepted = FilmMenuModal(dialog) == 1;
    if (accepted) {
        game<void(__cdecl *)()>(0x4092dd)();
        P profile = game<P>(gameSlot::profile);
        invoke(0x446d23, profile);
        invoke(gameEntry::loadGameChapter, gameAbi::slot(gameSlot::chapter), 1, 0, 0);
        profile[0x62] = 1;
        invoke(0x491c7f, profile);
        P settings = gameAbi::slot(gameSlot::settings);
        std::snprintf(reinterpret_cast<char *>(settings + 0xd9), 33, "%.32s", game<char *>(0x567631));
        invoke(gameEntry::saveGameOptions, settings);
    } else game<void(__cdecl *)()>(0x409285)();
    invoke(0x47b840, dialog);
    return accepted;
}

extern "C" void __fastcall DeletePlayerProfile(P self, void *)
{
    using views::invoke;
    P list = savedProfiles::profileItem(self, 2001);
    int index = invoke<int>(gameEntry::currentSelection, list);
    char name[256]{};
    if (index != -1) invoke(0x4e53ad, list, index, name);
    char *current = game<char *>(0x567631);
    if (!savedProfiles::confirmRemoval(name, current)) return;
    invoke(0x490fcd, game<P>(gameSlot::profile), name);
    invoke(0x4e527f, list, index);
    at<gameAbi::Method<void>>(at<P>(list, 0), 0xb4)(list);
    if (!_stricmp(name, current)) *current = 0;
    std::snprintf(reinterpret_cast<char *>(self + 0x101), 33, "%.32s", current);
    invoke(0x4cfa2f, savedProfiles::profileItem(self, 2008), self + 0x101, 1);
}

extern "C" void __fastcall SetupPlayerList(P self, void *)
{
    using views::invoke;
    P field = savedProfiles::profileItem(self, 2008);
    P current = game<P>(0x567631);
    invoke(0x4cfa2f, field, current, 1);
    at<int>(field, 0x88) = 31;
    at<int>(field, 0x2c) |= 0x80000;
    P list = savedProfiles::profileItem(self, 2001);
    ListProfiles(game<P>(gameSlot::profile), nullptr, list, nullptr);
    int index = invoke<int>(0x4e5174, list, current);
    if (index >= 0) invoke(gameEntry::chooseRow, list, index);
    P extra = savedProfiles::profileItem(self, 2041);
    at<gameAbi::Method<void>>(at<P>(extra, 0), 0xd4)(extra);
    at<gameAbi::Method<void, int>>(at<P>(extra, 0), 0xa8)(extra, 1);
    invoke(gameEntry::disableWindow, extra);
    invoke(0x47be2c, self);
}
