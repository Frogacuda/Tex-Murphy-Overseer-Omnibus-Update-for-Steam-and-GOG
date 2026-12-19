extern "C" void __fastcall DeleteSelectedSave(P self, void *)
{
    using views::invoke;
    P dialog = at<P>(self, 0);
    auto filename = savedProfiles::selection(dialog);
    if (!filename) {
        savedProfiles::confirm(22, 2);
        return;
    }
    P list = savedProfiles::profileItem(dialog, 2002);
    int index = invoke<int>(gameEntry::currentSelection, list);
    if (index == -1 || std::strpbrk(filename, "/\\:")) return;
    char caption[100]{}, message[256]{};
    P resources = gameAbi::slot(gameSlot::resources);
    invoke(gameEntry::getString, resources, 80, caption, 100);
    std::snprintf(message, sizeof(message), caption, filename);
    invoke(gameEntry::getString, resources, 82, caption, 100);
    if (invoke<int>(gameEntry::windowMessageDialog, at<P>(puzzle::manager(), 4), message, caption, 4) != IDYES) return;
    auto change = game<int(__cdecl *)(P)>(0x51a5f0);
    if (change(game<P>(0x53e86c))) return;
    bool deleted = DeleteFileA(filename) != FALSE;
    change(game<P>(0x53f9c8));
    if (!deleted) return;
    invoke(0x4e527f, list, index);
    at<gameAbi::Method<void>>(at<P>(list, 0), 0xb4)(list);
    ShowSavedDetails(self, nullptr, nullptr);
}
