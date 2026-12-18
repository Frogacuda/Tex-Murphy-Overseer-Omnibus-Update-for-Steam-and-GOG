namespace panelCommands
{
struct Suspended {
    P panel;
    int previous;
    bool open;
    explicit Suspended(P self) : panel(self), previous(at<int>(self, 12)), open(at<int>(self, 0x90) == 6)
    {
        if (open) at<int>(self, 0x90) = 5;
        views::invoke(0x405fe8, self, 1);
    }
    void resume(bool redraw = false) const
    {
        if (!open) return;
        at<int>(panel, 12) = previous;
        if (redraw) views::dispatch(at<P>(puzzle::manager(), 4), 0x74, 1);
        views::invoke(0x40487e, panel, 1, 1);
        if (at<int>(panel, 0x90) == 5) at<int>(panel, 0x90) = 6;
    }
};

static P mainPanel() { return at<P>(*game<P *>(0x53e848), 0xc0); }
static void finish() { game<void(__cdecl *)(int)>(0x41f130)(0); }

static void start(P self, bool load)
{
    Suspended dialog(self);
    if (load ? PickSavedProfile() : StartPlayerProfile()) {
        P panel = mainPanel();
        at<int>(panel, 0x108) = 0;
        if (load) {
            if (at<int>(panel, 0x90) == 6) at<int>(panel, 0x90) = 5;
            views::invoke(0x407451, panel, 0);
            views::invoke(0x405fe8, panel, 0);
            views::invoke(0x407491, panel, 0);
        }
        views::invoke(0x41e57f, *game<P *>(0x53e848));
    } else dialog.resume();
    finish();
}
}

extern "C" void __fastcall PanelNewGame(P self, void *) { panelCommands::start(self, false); }
extern "C" void __fastcall PanelLoadGame(P self, void *) { panelCommands::start(self, true); }

extern "C" void __fastcall PanelSaveGame(P self, void *)
{
    panelCommands::Suspended dialog(self);
    if (!ConfirmSelection()) dialog.resume();
    panelCommands::finish();
}

extern "C" void __fastcall PanelConfigure(P self, void *)
{
    panelCommands::Suspended dialog(self);
    game<void(__cdecl *)()>(0x40921f)();
    game<void(__cdecl *)()>(0x444094)();
    game<void(__cdecl *)()>(0x409285)();
    views::dispatch(self, 0x74, 1);
    dialog.resume(true);
    panelCommands::finish();
}

extern "C" void __fastcall PanelQuit(P self, void *)
{
    panelCommands::Suspended dialog(self);
    char title[81]{}, message[257]{};
    P resources = *game<P *>(0x53e844);
    views::invoke(0x4d986a, resources, 5, title, 80);
    views::invoke(0x4d986a, resources, 81, message, 256);
    game<void(__cdecl *)()>(0x40921f)();
    if (views::invoke<int>(0x4c0d51, self, message, title, MB_YESNO) == IDYES) {
        game<void(__cdecl *)()>(0x4092dd)();
        at<int>(panelCommands::mainPanel(), 0x108) = 0;
        (*game<P *>(0x53e85c))[1] = 1;
        *game<int *>(0x53ea18) = 1;
    } else {
        dialog.resume();
        game<void(__cdecl *)()>(0x409285)();
    }
}
