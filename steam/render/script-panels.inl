extern "C" P __fastcall FindWindowAtPoint(P self, void *, P root, int x, int y)
{
    if (at<int>(self, 0x18)) return at<P>(self, 0x10);
    if (!root) return nullptr;
    for (P child = at<P>(root, 0x38); child; child = at<P>(child, 0x40))
        if (P hit = FindWindowAtPoint(self, nullptr, child, x, y)) return hit;
    using HitTest = int(__thiscall *)(P, int, int);
    return at<HitTest>(at<P>(root, 0), 0x60)(root, x, y) ? root : nullptr;
}

extern "C" void __fastcall ComboCommand(P self, void *, P, int event)
{
    if (event == 500) {
        // DrawSelection reads the current row itself.
        views::invoke(0x4e0adb, self, P{});
    } else if (event == 501) {
        for (int id : {700, 701}) {
            P parent = at<P>(self, 0x30);
            if (parent) at<void(__thiscall *)(P,P,int)>(at<P>(parent, 0), 0x18)(parent, self, id);
        }
        views::invoke(0x4c1102, at<P>(self, 0xac));
        at<void(__thiscall *)(P)>(at<P>(self, 0), 0xac)(self);
    }
}

extern "C" void __fastcall SkipDistanceOperands(P self, void *)
{
    // The game consumes three words, a byte and one final word.
    // The distance calculation has no incoming flow or result store.
    at<P>(self, 0x14) += 9;
}

extern "C" void __fastcall RunSceneScript(P self, void *)
{
    self[0] = self[1] = 0;
    P &pc = at<P>(self, 0x14);
    if (!at<P>(self, 0x10) || !pc) return;
    if (!*game<P>(0x567735)) views::invoke(0x483904, *game<P *>(0x53e858));
    ++self[0xf];
    using Handler = void(__thiscall *)(P);
    while (!self[1]) {
        if (*game<P>(0x53a8a8)) game<void(__cdecl *)()>(0x4153ae)();
        if (*game<P>(0x53a8ac)) game<void(__cdecl *)()>(0x415401)();
        views::invoke(0x446eba, game<P>(0x567630));
        if (!pc || *pc >= 174) {
            self[1] = 1;
            break;
        }
        unsigned opcode = *pc++;
        game<Handler *>(0x53d5c0)[opcode](self);
    }
    --self[0xf];
}

extern "C" void __fastcall CluePageCommand(P self, void *, P sender, int)
{
    int id = at<int>(sender, 0x24);
    if (id == 1 || id == 2) {
        views::invoke(0x4c2390, self, 0);
        return;
    }
    if (self[0xc9f] & 1) return;
    int &page = at<int>(self, 0xc8b);
    if (id == 0x830 && page > 0) --page;
    else if (id == 0x82f && page < at<int>(self, 0xc8f)) ++page;
    else return;
    views::invoke(0x45499e, self, 1);
}

static void playScriptCue(P self, bool repeated)
{
    using views::invoke;
    int operand = *at<P>(self, 0x14)++;
    int id = invoke<int>(0x414794, self, operand) & 255;
    int loops = repeated ? *at<P>(self, 0x14)++ : 1;
    if (repeated && !at<int>(*game<P *>(0x53e850), 0x195)) return;
    P sound = invoke<P>(0x4f924d, *game<P *>(0x53e9cc), id);
    if (!sound) return;
    P mixer = *game<P *>(0x53e9d0);
    int channel = invoke<int>(0x4f1f54, mixer, sound, loops ? loops : -1, -1);
    if (channel < 0 || channel >= 10) return;
    game<int *>(0x53d590)[channel] = id;
    P options = *game<P *>(0x53e850);
    bool muted = at<int>(options, 0x105) || at<int>(options, 0x21);
    float volume = muted ? 0.f : float(at<int>(options, 0x1d) / 100.0);
    invoke(0x4f2cee, mixer, channel, volume);
    StartCue(mixer, nullptr, channel);
}

extern "C" void __fastcall OpenScriptPanel(P self, void *)
{
    using views::invoke;
    if (!self[0x25]) {
        P root = *game<P *>(0x53e848);
        if (!*game<P>(0x567735)) {
            invoke(0x4f6fef, *game<P *>(0x53e9cc), 0, 0);
            invoke(0x41e969, root, 0);
            invoke(0x47f93c, at<P>(root, 0xbc));
            for (int off : {0xbc, 0xb8, 0xc0}) invoke(0x4c1081, at<P>(root, off));
        }
        invoke(0x4c1081, at<P>(root, 0xb4));
        invoke(0x4d4373, puzzle::cursor(), 1);
        P panel = at<P>(root, 0xc0);
        at<int>(panel, 0x10c) = 1;
        invoke(0x4c1081, panel);
        at<int>(panel, 0xc) = 1;
        invoke(0x4275e2, *game<P *>(0x53b118), 0, -1);
        invoke(0x40487e, panel, 1, 1);
        P canvas = at<P>(puzzle::manager(), 0x1c);
        invoke(0x4d2973, puzzle::cursor(), at<int>(canvas, 8) / 4, at<int>(canvas, 12) / 2);
        invoke(0x4d4c88, puzzle::cursor(), 1);
        self[0x25] = 1;
    }
    self[1] = 1;
}

extern "C" void __fastcall PlayScriptSound(P self, void *) { playScriptCue(self, false); }
extern "C" void __fastcall RepeatScriptSound(P self, void *) { playScriptCue(self, true); }

extern "C" void __fastcall PresentScriptChoices(P self, void *, int count)
{
    using views::invoke;
    auto panel = [](int offset) { return at<P>(*game<P *>(0x53e848), offset); };
    invoke(0x491a41, game<P>(0x567630));
    at<P>(self, 0x18) = at<P>(self, 0x14)-1;
    invoke(0x42dfa4, panel(0xb0));
    self[0x22] = 0;
    for (int i = 0; i < count; ++i) {
        P label = invoke<P>(0x4143ef, self);
        int style = 0;
        if (*label == '^' && label[1] && label[2]) {
            style = label[1]-'0';
            label += 3;
        }
        invoke(0x42c656, panel(0xb0), label, style);
    }
    at<P>(self, 0x1c) = at<P>(self, 0x14);
    if (self[0x21]) {
        invoke(0x4772c6, panel(0xac), 1);
        views::dispatch(panel(0xac), 0xa4);
    } else invoke(0x42ee79, panel(0xb0));
    self[0x20] = 0;
    self[1] = 1;
    self[0] = 0;
}

extern "C" void __fastcall PlayCyclicNarration(P script, void *)
{
    using views::invoke;
    if (at<unsigned short>(script, 3) == 64) {
        int &next = *game<int *>(0x53d580);
        int id = 20+next;
        next = (next+1)%3;
        P mixer = *game<P *>(0x53e9d0);
        int &channel = at<int>(script, 0x98d);
        StopCue(mixer, nullptr, channel);
        char caption[256]{};
        P overlay = at<P>(*game<P *>(0x53e848), 0xc4);
        if (game<int(__cdecl *)(int,int,char *,int)>(0x45ab7e)(96,id,caption,0))
            invoke(0x49aad8, overlay, caption, 0);
        P sound = game<P(__cdecl *)(int,int)>(0x45aa70)(96,id);
        int cue = AttachNarration(mixer, nullptr, sound);
        P options = *game<P *>(0x53e850);
        int volume = at<int>(options,0x105) || at<int>(options,0x21) ? 0 : at<int>(options,0x2d);
        float gain = float(invoke<int>(0x414380, script)*volume/10000.0);
        invoke(0x4f2cee, mixer, cue, gain);
        StartCue(mixer, nullptr, cue);
        invoke(0x49ad71, overlay, cue);
        channel = cue;
    }
    script[1] = 1;
}
