namespace savedProfiles
{
static P profileItem(P dialog, int id)
{
    return views::invoke<P>(gameEntry::dialogItem, dialog, id);
}

static int confirm(int message, int buttons)
{
    char title[100]{}, body[200]{};
    P resources = gameAbi::slot(gameSlot::resources);
    char *caption = views::invoke<char *>(gameEntry::getString, resources, 15, title, 100);
    char *text = views::invoke<char *>(gameEntry::getString, resources, message, body, 200);
    return views::invoke<int>(gameEntry::windowMessageDialog, at<P>(puzzle::manager(), 4), text, caption, buttons);
}
static bool confirmRemoval(const char *name, const char *saved)
{
    if (!*name) {
        confirm(14, 2);
        return false;
    }
    if (*game<P>(0x569630) && !_stricmp(name, saved)) {
        confirm(16, 2);
        return false;
    }
    if (confirm(17, 4) != IDYES) return false;
    return true;
}

}

extern "C" int __cdecl PickSavedProfile()
{
    alignas(4) unsigned char dialog[0x208]{};
    InitSavedSelection(dialog, nullptr);
    game<void(__cdecl *)()>(0x40921f)();
    int result = FilmMenuModal(dialog);
    game<void(__cdecl *)()>(result ? 0x4092dd : 0x409285)();
    if (result) {
        P settings = gameAbi::slot(gameSlot::settings);
        std::snprintf(reinterpret_cast<char *>(settings + 0xd9), 33, "%.32s", game<char *>(0x567631));
    }
    views::invoke(0x46d360, dialog);
    return result;
}

extern "C" void __fastcall ShowSavedDetails(P self, void *, P data)
{
    auto set = [self](int id, P text) {
        P field = savedProfiles::profileItem(at<P>(self, 0), id);
        at<gameAbi::Method<void, P, int>>(at<P>(field, 0), 0xc8)(field, text, 0);
    };
    if (!data) {
        for (int id : {2032, 2022, 2021, 2020}) set(id, nullptr);
        return;
    }
    views::invoke(gameEntry::beginWindowPaint, puzzle::manager(), P{});
    views::invoke(0x46d15c, self, data);
    char name[37]{};
    std::snprintf(name, sizeof(name), "%.32s.%.3s", game<char *>(0x567631),
                  reinterpret_cast<char *>(data + 0x87));
    set(2032, reinterpret_cast<P>(name));
    set(2022, data + 0x41);
    set(2021, data + 0x22);
    set(2020, data + 0x8b);
    views::invoke(gameEntry::finishWindowPaint, puzzle::manager());
}

namespace savedProfiles
{
static void clearDetails(P self)
{
    views::invoke(0x4e551d, profileItem(self, 2002), 0);
    ShowSavedDetails(at<P>(self, 0x101), nullptr, nullptr);
}
}

extern "C" void __fastcall RemoveSavedProfile(P self, void *)
{
    using namespace savedProfiles;
    using views::invoke;
    P combo = profileItem(self, 2001);
    int index = invoke<int>(0x4e0769, combo);
    char name[256]{};
    if (index != -1) invoke(0x4e08dd, combo, index, name);
    auto saved = reinterpret_cast<char *>(self + 0x106);
    if (!confirmRemoval(name, saved)) return;
    invoke(0x490fcd, game<P>(gameSlot::profile), name);
    invoke(0x4e084d, combo, index);
    at<gameAbi::Method<void>>(at<P>(combo, 0), 0xb4)(combo);
    *game<P>(0x567631) = 0;
    clearDetails(self);
    if (!std::strcmp(name, saved)) {
        *saved = 0;
        return;
    }
    combo = profileItem(self, 2001);
    int restore = invoke<int>(0x4e07f9, combo, saved);
    if (restore == -1) return;
    invoke(0x4e078d, combo, restore);
    at<gameAbi::Method<void, P, int>>(at<P>(self, 0), 0x18)(self, combo, 700);
}

extern "C" void __fastcall SavedProfileEvent(P self, void *, P widget, int event)
{
    using namespace savedProfiles;
    using views::invoke;
    P focus = at<P>(puzzle::manager(), 8);
    switch (at<int>(widget, 0x24)) {
    case 1: invoke(0x46de6b, self); break;
    case 2:
        std::memcpy(game<P>(gameSlot::profile), self + 0x105, 256);
        invoke(gameEntry::endDialog, self, 0);
        break;
    case 9: at<gameAbi::Method<void>>(at<P>(self, 0), 0x14)(self); break;
    case 2041: invoke(0x46e156, self); break;
    case 2004: invoke(0x46beac, at<P>(self, 0x101)); break;
    case 2003: RemoveSavedProfile(self, nullptr); break;
    case 2001: {
        if (event != 700) break;
        clearDetails(self);
        P combo = profileItem(self, 2001);
        int index = invoke<int>(0x4e0769, combo);
        if (index == -1) {
            *game<P>(0x567631) = 0;
            break;
        }
        invoke(0x4e08dd, combo, index, game<P>(0x567631));
        invoke(gameEntry::setFocusCapture, puzzle::manager(), self, 1);
        at<gameAbi::Method<void>>(at<P>(self, 0), 0xac)(self);
        invoke(0x46c666, at<P>(self, 0x101));
        invoke(gameEntry::setFocusCapture, puzzle::manager(), P{}, 0);
        P list = profileItem(self, 2002);
        at<gameAbi::Method<void>>(at<P>(list, 0), 0xb4)(list);
        break;
    }
    }
    if (focus) at<gameAbi::Method<void>>(at<P>(focus, 0), 0xac)(focus);
}
