namespace profileRestore {
using views::invoke;

extern "C" int __fastcall RestoreSavedProfile(P s, void *)
{
    BYTE header[256]{};
    if (ReadScene(s, nullptr, game<char *>(0x540708), header, 3) == -1)
        return -1;
    header[64] = 0;
    const char *player = reinterpret_cast<const char *>(header + 1);
    if (!strcmp(reinterpret_cast<const char *>(s + 1), player))
        return 0;
    char file[70];
    sprintf_s(file, "%s.plr", player);
    auto load = [&]() { return invoke<int>(0x491972, game<P>(gameSlot::profile), file, game<P>(gameSlot::profile), 1) != -1; };
    auto create = [&](const char *name) {
        invoke(0x44654e, game<P>(gameSlot::profile), name, int(header[0xde]));
        invoke(0x491c7f, s);
    };
    auto select = [](const char *name) { memcpy(gameAbi::slot(gameSlot::settings) + 0xd9, name, strlen(name) + 1); };
    if (load())
        select(player);
    else
    {
        create(player);
        select(player);
        if (!load())
        {
            create("player00");
            select("player00");
        }
    }
    return 0;
}
} // namespace profileRestore
