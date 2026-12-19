P config()
{
    return gameAbi::slot(gameSlot::settings);
}
P item(P dialog, int id)
{
    return game<gameAbi::Method<P, int>>(gameEntry::dialogItem)(dialog, id);
}
void checkedItem(P dialog, int id, bool value, bool radio = false)
{
    if (auto c = item(dialog, id))
        game<gameAbi::Method<void, int>>(radio ? 0x4d619c : 0x4d7992)(c, value);
}
void disable(P c)
{
    if (c)
        game<gameAbi::Method<void>>(gameEntry::disableWindow)(c);
}
static void styleCombo(P box)
{
    struct Colors { unsigned char values[48]; };
    auto apply = game<void(__thiscall *)(P, Colors)>(0x4c0e1f);
    if (!box) return;
    Colors outer = at<Colors>(box, 0x50);
    auto set = [](Colors &colors, unsigned index, unsigned rgb) {
        auto *triple = colors.values + 3 * index;
        triple[0] = static_cast<unsigned char>(rgb >> 16);
        triple[1] = static_cast<unsigned char>(rgb >> 8);
        triple[2] = static_cast<unsigned char>(rgb);
    };
    set(outer, 0, 0x556b75);
    set(outer, 4, 0);
    set(outer, 7, 0x00ffff);
    set(outer, 11, 0x556b75);
    apply(box, outer);
    if (P list = at<P>(box, 0xac)) {
        Colors inner = at<Colors>(list, 0x50);
        set(inner, 0, 0);
        set(inner, 4, 0xfc9400);
        set(inner, 7, 0xffffff);
        set(inner, 11, 0x0000c0);
        set(inner, 12, 0xffffff);
        apply(list, inner);
    }
}

void fillCombo(P box, const std::vector<std::string> &names, int index)
{
    if (!box)
        return;
    game<gameAbi::Method<int>>(0x4e092f)(box);
    for (auto &name : names)
        game<int(__thiscall *)(P, const char *, int)>(0x4e07cb)(box, name.c_str(), 0);
    game<gameAbi::Method<int, int>>(0x4e078d)(box, index);
    styleCombo(box);
}
void basicValues(P dialog)
{
    auto &p = menu.draft;
    checkedItem(dialog, 2090, at<int>(config(), 0x169) != 0);
    checkedItem(dialog, 2091, at<int>(config(), 0x16d) != 0);
    checkedItem(dialog, 2415, p.classic, true);
    checkedItem(dialog, 2416, !p.classic, true);
    for (int i = 0; i < 3; i++)
    {
        checkedItem(dialog, 2400 + i, at<int>(config(), 0x175) == i, true);
        checkedItem(dialog, 2411 - i, i == p.mode, true);
    }
    std::vector<std::string> modes;
    for (auto [w, h] : p.panel().modes)
        modes.push_back(std::to_string(w) + " x " + std::to_string(h));
    fillCombo(item(dialog, 2900), modes, p.resolution());
}
// Keep the hardware choices so switching back restores them. The effective
// state is enforced in the renderer even when a saved profile requests both.
void hardwareOptions(P dialog)
{
    const auto &p = menu.draft;
    for (int id : {2772, 2773})
    {
        checkedItem(dialog, id, !p.warp && (id == 2772 ? p.msaa : p.aniso));
        if (auto control = item(dialog, id))
            game<gameAbi::Method<void>>(p.warp ? gameEntry::disableWindow : gameEntry::enableWindow)(control);
    }
}
void advancedValues(P dialog)
{
    for (auto &p : preferences)
        if (p.control && p.control < 2900)
            checkedItem(dialog, p.control, menu.draft.*p.field);
    hardwareOptions(dialog);
    checkedItem(dialog, 2767, menu.draft.warp, true);
    checkedItem(dialog, 2768, !menu.draft.warp, true);
    checkedItem(dialog, 2400, !menu.draft.surround, true);
    checkedItem(dialog, 2401, menu.draft.surround, true);
}
