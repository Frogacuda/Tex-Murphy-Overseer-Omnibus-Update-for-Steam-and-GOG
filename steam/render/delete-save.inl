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
    int index = invoke<int>(0x4e4882, list);
    if (index == -1 || std::strpbrk(filename, "/\\:")) return;
    char caption[100]{}, message[256]{};
    P resources = *game<P *>(0x53e844);
    invoke(0x4d986a, resources, 80, caption, 100);
    std::snprintf(message, sizeof(message), caption, filename);
    invoke(0x4d986a, resources, 82, caption, 100);
    if (invoke<int>(0x4c0d51, at<P>(puzzle::manager(), 4), message, caption, 4) != IDYES) return;
    auto change = game<int(__cdecl *)(P)>(0x51a5f0);
    if (change(game<P>(0x53e86c))) return;
    bool deleted = DeleteFileA(filename) != FALSE;
    change(game<P>(0x53f9c8));
    if (!deleted) return;
    invoke(0x4e527f, list, index);
    at<void(__thiscall *)(P)>(at<P>(list, 0), 0xb4)(list);
    ShowSavedDetails(self, nullptr, nullptr);
}
