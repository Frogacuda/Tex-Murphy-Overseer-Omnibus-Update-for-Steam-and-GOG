extern "C" void __fastcall InitializeGameState(P state, void *)
{
    using views::invoke;
    memset(state+0x100, 0, 0x1f00);
    state[0x1c9] = 1;
    if (P script = *game<P *>(0x53e85c)) {
        invoke(0x41491e, script, 100);
        invoke(0x414943, script, 0);
    }
    state[0x1c8] = state[0x61];
    state[0x3d2] = (*game<P *>(0x53e9cc))[0x99c];
    if (P inventory = *game<P *>(0x53f578)) invoke(0x46841b, inventory, 0);
    invoke(0x4466c9, state, game<P>(0x53d3e8));
    invoke(0x446641, state, 39, 2);
    if (P hud = *game<P *>(0x53e848)) invoke(0x42dfa4, at<P>(hud, 0xb0));
    invoke(0x44692f, state, 1, 1);
    if (P panel = *game<P *>(0x53b118)) invoke(0x4276f4, panel);
    if (state[0xffb] != 2) state[0xffb] = 1;
    state[0x2001] = 1;
    invoke(0x446768, state, 15, 1);
    at<DWORD>(state, 0x2002) = GetTickCount();
    at<DWORD>(state, 0x2006) = 0;
}

extern "C" void __fastcall RecordPositionSample(P self, void *, int x, int y)
{
    int &index = at<int>(self, 0x523);
    views::invoke(0x413f2e, self, x, y, index);
    int region = at<int>(self, 0x4db);
    int &previous = at<int>(self, 0x527);
    if (region == -1 && previous == region) return;
    previous = region;
    int &remaining = at<int>(self, 0x570);
    --remaining;
    P sample = at<P>(self, 0x51f)+4*index;
    at<short>(sample, 0) = short(x);
    at<short>(sample, 2) = short(y);
    if (++index == 4000) index = 0;
    for (int i = 0; i < 15; ++i) {
        P record = self+0x5b8+i*0x60;
        auto &flags = record[0x5f];
        if ((flags & 3) != 1) continue;
        if (at<int>(record, 0x1e) == index) flags &= ~8;
        if (!remaining) views::invoke(0x4108d9, self, record);
    }
    if (!remaining) remaining = 8;
}

extern "C" int __cdecl SetStartupCanvas(unsigned char mode)
{
    // Each resolution had four depth variants. The compositor always uses 32 bits.
    int width = 640, height = 480;
    if (mode >= 7 && mode <= 25 && mode % 5 != 1) {
        static constexpr int sizes[][2] = {{800,600}, {1024,768}, {1280,1024}, {1600,1200}};
        auto &size = sizes[(mode-7)/5];
        width = size[0];
        height = size[1];
    }
    return Mode(*game<P *>(0x564f14), nullptr, width, height, 32, 0, 0);
}

extern "C" void __cdecl ResetGameSession()
{
    using views::invoke;
    auto pointer = [](int style) { views::invoke(0x4d0656, at<P>(puzzle::manager(), 0xd4), style); };
    auto hud = []() { return *game<P *>(0x53e848); };
    pointer(6);
    game<void(__cdecl *)()>(0x415149)();
    P script = *game<P *>(0x53e85c);
    script[1] = 1;
    script[0] = 0;
    if (P choices = at<P>(hud(), 0xb0)) {
        invoke(0x42dfa4, choices);
        views::dispatch(choices, 0xa8, 1);
    }
    *game<int *>(0x53c778) = 0;
    game<void(__cdecl *)()>(0x43ff49)();
    invoke(0x407451, at<P>(hud(), 0xb8), 0);
    invoke(0x407451, at<P>(hud(), 0xc0), 0);
    invoke(0x41e969, hud(), 0);
    invoke(0x47f93c, at<P>(hud(), 0xbc));
    invoke(0x4f2944, *game<P *>(0x53e9d0));
    invoke(0x4f7f4f, *game<P *>(0x53e9cc));
    invoke(0x41ea3b, hud(), 0);
    invoke(0x41e46a, hud());
    views::dispatch(hud(), 0x74, 1);
    InitializeGameState(game<P>(0x567630), nullptr);
    *game<P>(0x569630) = *game<P>(0x567735) = 0;
    DWORD start = GetTickCount();
    for (;;) {
        DWORD elapsed = GetTickCount()-start;
        if (elapsed >= 2000) break;
        ResetPump(elapsed);
    }
    pointer(5);
}
