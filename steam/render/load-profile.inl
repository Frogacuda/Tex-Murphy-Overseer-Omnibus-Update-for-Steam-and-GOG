namespace savedProfiles
{
static bool readProfile(P buffer)
{
    char file[37]{};
    std::snprintf(file, sizeof(file), "%.32s.plr", game<char *>(0x567631));
    return !views::invoke<int>(0x491972, game<P>(0x567630), file, buffer, 1);
}

static char *selection(P self)
{
    P name = profileItem(self, 2032);
    return at<char *(__thiscall *)(P)>(at<P>(name, 0), 0xcc)(name);
}
}

extern "C" void __fastcall SetupSavedProfiles(P self, void *)
{
    using views::invoke;
    using savedProfiles::profileItem;
    P canvas = at<P>(puzzle::manager(), 0x1c);
    auto bounds = at<raster::Region>(self, 0x14);
    int x = (at<int>(canvas, 8) - std::abs(bounds.right - bounds.left) - 1) / 2;
    int y = (at<int>(canvas, 12) - std::abs(bounds.bottom - bounds.top) - 1) / 2;
    at<void(__thiscall *)(P, int, int)>(at<P>(self, 0), 0xbc)(self, x, y);
    P extra = profileItem(self, 2041);
    at<void(__thiscall *)(P)>(at<P>(extra, 0), 0xd4)(extra);
    at<void(__thiscall *)(P, int)>(at<P>(extra, 0), 0xa8)(extra, 1);
    invoke(0x4c1102, extra);
    P combo = profileItem(self, 2001);
    ListProfiles(game<P>(0x567630), nullptr, nullptr, combo);
    int index = invoke<int>(0x4e07f9, combo, game<P>(0x567631));
    if (index != -1) invoke(0x4e078d, combo, index);
    invoke(0x46da28, self);
    invoke(0x46ca2f, at<P>(self, 0x101));
    at<void(__thiscall *)(P)>(at<P>(self, 0), 0xac)(self);
    at<void(__thiscall *)(P)>(at<P>(self, 0), 0xa4)(self);
    invoke(0x4c7e0d, puzzle::manager(), self, 1);
    invoke(0x46c666, at<P>(self, 0x101));
    invoke(0x4c7e0d, puzzle::manager(), P{}, 0);
    P list = profileItem(self, 2002);
    at<void(__thiscall *)(P)>(at<P>(list, 0), 0xb4)(list);
    at<void(__thiscall *)(P)>(at<P>(self, 0), 0xac)(self);
}

// Disabled control 2041 probes the profile but never commits a scene.
extern "C" void __fastcall InspectSavedProfile(P self, void *)
{
    unsigned char profile[256]{};
    if (savedProfiles::readProfile(profile)) savedProfiles::selection(self);
}

extern "C" void __fastcall LoadSavedProfile(P self, void *)
{
    using views::invoke;
    P state = game<P>(0x567630);
    char *file = savedProfiles::selection(self);
    if (!file) {
        std::memcpy(state, self + 0x105, 256);
        invoke(0x4c2390, self, 0);
        return;
    }
    unsigned char profile[256]{}, header[256]{};
    if (!savedProfiles::readProfile(profile) || ReadScene(state, nullptr, file, header, 3)) return;
    std::memcpy(state, profile, sizeof(profile));
    *game<P>(0x5677f8) = header[0xde];
    if (state[0x61] != header[0xde]) {
        state[0x61] = header[0xde];
        invoke(0x491c7f, state);
    }
    invoke(0x4276f4, *game<P *>(0x53b118));
    P input = *game<P *>(0x53e85c);
    input[0x21] = input[0x22] = input[0x25] = 0;
    P root = *game<P *>(0x53e848);
    invoke(0x4781fe, at<P>(root, 0xac), 0);
    invoke(0x42ec07, at<P>(root, 0xb0), 0);
    invoke(0x468693, *game<P *>(0x53f578), 0);
    invoke(0x46841b, *game<P *>(0x53f578), 0);
    at<void(__thiscall *)(P)>(at<P>(self, 0), 0xac)(self);
    invoke(0x41ea3b, root, 0);
    if (state[0x105])
        invoke(0x46b5c4, *game<P *>(0x53e84c), int(at<unsigned short>(state, 0x103)),
               int(at<unsigned short>(state, 0x109)), 0);
    else
        invoke(0x483563, *game<P *>(0x53e858), int(at<unsigned short>(state, 0x100)), 0, 0);
    at<void(__thiscall *)(P, int)>(at<P>(self, 0), 0xa8)(self, 0);
    invoke(0x4c2390, self, 1);
}
