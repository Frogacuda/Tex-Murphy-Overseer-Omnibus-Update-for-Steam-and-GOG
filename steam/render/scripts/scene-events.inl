namespace sceneEvents {
using views::invoke;
using views::dispatch;
static P root() { return *game<P *>(0x53e848); }
static P script() { return *game<P *>(0x53e85c); }
static P inventory() { return *game<P *>(0x53f578); }
static bool expanded(P panel)
{
    int state = at<int>(panel, 0x90);
    return state == 5 || state == 6;
}

extern "C" void __fastcall PanFromPointer(P self, void *, int x, int y)
{
    const float speed = controls::pointerSpeed();
    // Modifiers replace the speed only outside the proportional zone.
    auto axis = [speed](int delta) {
        if (delta > 100) return -speed;
        if (delta < -100) return speed;
        return -delta / 100.0f;
    };
    viewMotion::TurnView(*game<P *>(0x53e9cc), nullptr, axis(x-at<int>(self, 0x90)));
    viewMotion::MoveForward(*game<P *>(0x53e9cc), nullptr, axis(y-at<int>(self, 0x94)));
}

extern "C" void __fastcall DropSceneItem(P, void *, int x, int y)
{
    if (at<int>(*game<P *>(0x53e9dc), 0x18) || !*game<int *>(0x53c7b8)) return;
    int id = *game<int *>(0x53c7a4);
    game<void(__cdecl *)()>(0x43ff49)();
    if (*game<P>(0x567735)) {
        invoke(0x4c1102, at<P>(root(), 0xb8));
        if (script()[0x22]) {
            at<int>(script(), 11) = id;
            script()[0x20] = 1;
        }
        return;
    }
    int target = invoke<int>(0x482bcf, *game<P *>(0x53e858), x, y);
    if (target == -1) return;
    at<short>(script(), 3) = 64;
    *game<short *>(0x567bf7) = static_cast<short>(id);
    invoke(0x414967, script(), target);
    if ((game<P>(0x567c17)[id] & 3) == 1) RefreshInventorySlots(inventory(), nullptr, 1);
}

static void leaveNavigation(P self)
{
    invoke(0x41e969, self, 0);
    invoke(0x47f93c, at<P>(self, 0xbc));
}

extern "C" void __fastcall SceneHotKey(P self, void *, int key)
{
    if (*game<int *>(0x53c7b8)) game<void(__cdecl *)()>(0x43ff49)();
    invoke(0x41d612, self, key);
    if (invoke<int>(0x4bf372, self)) {
        if (key == 'F') *game<P>(0x5679e8) = 1;
        if (key == 'D') *game<P>(0x5679e9) = 1;
        return;
    }
    switch (key) {
    case VK_F1: leaveNavigation(self); dispatch(self, 0x14); break;
    case VK_F2: leaveNavigation(self); invoke(0x408cb7, at<P>(self, 0xb4)); break;
    case VK_F3: leaveNavigation(self); invoke(0x408abe, at<P>(self, 0xb4)); break;
    case VK_F4: leaveNavigation(self); invoke(0x408f57, at<P>(self, 0xb4)); break;
    case VK_F9: leaveNavigation(self); invoke(0x408df3, at<P>(self, 0xb4)); break;
    }
}

static void center(P self)
{
    P canvas = at<P>(puzzle::manager(), 0x1c);
    const auto &box = at<raster::Region>(self, 0x14);
    dispatch(self, 0xbc, (at<int>(canvas, 8)-abs(box.right-box.left)-1)/2,
        (at<int>(canvas, 12)-abs(box.bottom-box.top)-1)/2);
}

extern "C" void __fastcall FormatProfileDialog(P self, void *)
{
    center(self);
    for (int id : {0x832, 0x833}) {
        P child = invoke<P>(0x4c4845, self, id);
        char value[80]{};
        _snprintf_s(value, _TRUNCATE, dispatch<const char *>(child, 0xcc),
            *game<P *>(0x53e854) + (id == 0x832 ? 13 : 21));
        dispatch(child, 0xc8, value, 0);
    }
}

extern "C" void __fastcall RunJournalPanel(P self, void *, int mode)
{
    at<int>(self, 0x108) = 1;
    invoke(0x4c1102, at<P>(root(), 0xbc));
    invoke(0x4c1102, at<P>(root(), 0xb8));
    auto &menu = at<int>(at<P>(root(), 0xb4), 0x90);
    if (menu == 6) menu = 5;
    invoke(0x4c1081, at<P>(root(), 0xb4));
    invoke(0x405fe8, at<P>(root(), 0xb4), 0);
    if (!*game<P>(0x567735)) {
        invoke(0x4f6fef, *game<P *>(0x53e9cc), 0, 0);
        leaveNavigation(root());
    }
    auto &side = at<int>(at<P>(root(), 0xac), 0x90);
    if (side == 6) side = 5;
    invoke(0x477677, at<P>(root(), 0xac), 0);
    invoke(0x4c1102, at<P>(root(), 0xac));
    at<int>(self, 0x10c) = at<int>(self, 12) = 1;
    invoke(0x4275e2, *game<P *>(0x53b118), 0, -1);
    invoke(0x407491, self, 1);
    invoke(0x40487e, self, 1, mode & 255);
    if (at<int>(self, 0x90) == 5) at<int>(self, 0x90) = 6;
    while (at<int>(self, 0x108)) game<void(__cdecl *)()>(0x42a8d8)();
}

extern "C" void __fastcall ResetJournalScroll(P self, void *)
{
    invoke(0x49736e, *game<P *>(0x53e9dc), 1);
    int &pages = at<int>(self, 0x114), &page = at<int>(self, 0x118);
    pages = *game<short *>(0x56872b) - at<int>(*game<P *>(0x53b118), 0xd6) + 1;
    page = *game<short *>(0x56872d);
    if (pages <= 0) pages = page = 0;
    else if (page >= pages) page = pages-1;
    *game<short *>(0x56872d) = static_cast<short>(page);
    invoke(0x43aca0, self, 0);
    at<int>(self, 0x11c) = page * *game<int *>(0x564830) / std::max(1, pages-1);
    at<int>(self, 0x88) = at<int>(self, 0x104);
    invoke(0x4275e2, *game<P *>(0x53b118), at<int>(self, 0x94) | int(expanded(self)), -1);
    invoke(0x43a951, self);
    invoke(0x43abb4, self, 0);
}

static void refreshSlots(P self)
{
    RefreshInventorySlots(inventory(), nullptr, expanded(self) || at<int>(self, 0x94));
}

extern "C" void __fastcall ResetInventoryPages(P self, void *)
{
    invoke(0x447304, at<P>(self, 0xec), at<int>(self, 0x14), at<int>(self, 0x18));
    int capacity = at<int>(inventory(), 0x2fe);
    int &pages = at<int>(self, 0xfc);
    pages = capacity > 0 ? std::max(0, (*game<short *>(0x567d97)+capacity-1)/capacity) : 0;
    invoke(0x43ef59, self, 0);
    at<int>(self, 0x104) = pages == 1 ? 0 : at<int>(self, 0x100) * *game<int *>(0x564848) / (pages-1);
    refreshSlots(self);
    invoke(0x43ec23, self);
    invoke(0x43ee6d, self, 0);
    game<void(__cdecl *)()>(0x43fe7d)();
}

extern "C" void __fastcall PickInventoryEntry(P self, void *, int x, int y)
{
    if (at<int>(self, 0x90) == 3) return invoke(0x40487e, self, 1, 1);
    invoke(0x44026c, self);
    int slot = 0;
    int id = invoke<int>(0x4678dc, inventory(), x-at<int>(self, 0x14), y-at<int>(self, 0x18), &slot);
    if (id == -1 || (*game<int *>(0x53c7b8) && id != *game<int *>(0x53c7a4))) return;
    game<void(__cdecl *)()>(0x43ff49)();
    invoke(0x4c85b7, puzzle::manager(), 5);
    StopCue(*game<P *>(0x53e9d0), nullptr, at<int>(script(), 0x98d));
    at<int>(script(), 0x98d) = -1;
    invoke(0x42f600, inventory(), id);
    invoke(0x43f103, self, 0);
    dispatch(root(), 0x74, 1);
    refreshSlots(self);
}

extern "C" void __cdecl RunSceneEvents()
{
    while (!*game<int *>(0x53ea18)) {
        GameplayPump(-1);
        P manager = puzzle::manager();
        if (at<int>(manager, 0x98)) {
            at<int>(at<P>(root(), 0xc0), 0x108) = 0;
            at<int>(manager, 0x98) = at<int>(manager, 0) = 1;
            *game<int *>(0x53e9f8) = *game<int *>(0x53ea18) = 1;
            continue;
        }
        if (*game<P>(0x569630) && *script()) {
            short &tick = *game<short *>(0x55f184);
            tick = (tick+1)%10;
            invoke(0x454269, script());
        }
        if (!*game<P>(0x569630)) continue;
        if (*game<P>(0x567735)) {
            if (!invoke<int>(0x41430f, script())) invoke(0x46b16f, *game<P *>(0x53e84c));
        } else invoke(0x4837c7, *game<P *>(0x53e858));
    }
}
}
