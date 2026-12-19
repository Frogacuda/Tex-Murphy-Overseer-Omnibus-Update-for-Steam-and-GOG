namespace views
{
static P attachSelection(P self, unsigned offset)
{
    P panel = allocate(0x10c);
    at<P>(self, offset) = panel ? invoke<P>(0x46b9d0, panel, self) : nullptr;
    invoke(0x4c4cb4, self);
    invoke(gameEntry::customizeDialog, self, P{}, 1, P{}, 8, 16, 0, 0, 640, 480);
    return self;
}
}

extern "C" P __fastcall InitConfirmSelection(P self, void *)
{
    views::init(self, 1001, 0x52bd68);
    views::sizeToParent(self);
    return views::attachSelection(self, 0x108);
}

extern "C" P __fastcall InitSavedSelection(P self, void *)
{
    views::init(self, 1000, 0x52c800);
    memcpy(self + 0x105, game<P>(gameSlot::profile), 256);
    return views::attachSelection(self, 0x101);
}

extern "C" int __cdecl ConfirmSelection()
{
    using views::invoke;
    if (!*game<P>(0x569630)) {
        char caption[100]{}, message[100]{};
        P resources = gameAbi::slot(gameSlot::resources);
        char *title = invoke<char *>(gameEntry::getString, resources, 15, caption, 100);
        char *text = invoke<char *>(gameEntry::getString, resources, 24, message, 100);
        invoke<int>(gameEntry::windowMessageDialog, at<P>(puzzle::manager(), 4), text, title, 2);
        return 0;
    }
    alignas(4) unsigned char dialog[0x10c]{};
    InitConfirmSelection(dialog, nullptr);
    game<void(__cdecl *)()>(0x40921f)();
    bool accepted = FilmMenuModal(dialog) == 1;
    game<void(__cdecl *)()>(accepted ? 0x4092dd : 0x409285)();
    invoke(0x448021, dialog);
    return accepted;
}

extern "C" void __fastcall SetupKeyGraphics(P self, void *)
{
    using views::invoke;
    unsigned char frames[] = {0, 1, 255};
    for (int i = 0; i < 18; ++i) {
        char name[32];
        std::snprintf(name, sizeof(name), "keyg%02d.gif", i);
        P key = invoke<P>(gameEntry::dialogItem, self, 2200 + i);
        if (!key) continue;
        invoke(0x4cdae3, key, game<P>(0x53fe10), name);
        invoke(0x4ce11b, key, 2, frames, 150, 0, 0, 0);
        invoke(0x4cc8ab, key, 1);
    }
    if (P ok = invoke<P>(gameEntry::dialogItem, self, 1)) invoke(0x4cc8ab, ok, 1);
    invoke(gameEntry::startPatternDialog, self);
}

extern "C" P __fastcall InitPassGraphic(P self, void *, int number)
{
    views::invoke<P>(0x440340, self, 18);
    at<P>(self, 0) = game<P>(0x52c5d8);
    if (!self[0x4da]) {
        char name[20];
        std::snprintf(name, sizeof(name), "pass%02d.gif", number);
        P image = game<P(__cdecl *)(P, char *)>(gameEntry::loadPanelArt)(game<P>(0x53e824), name);
        if (image) {
            views::invoke(gameEntry::blitCanvas, at<P>(self, 0x101), 368, 67, image);
            puzzle::dispose(image);
        }
    }
    return self;
}

extern "C" P __fastcall InitLabelWindow(P self, void *, P parent, int id)
{
    using views::invoke;
    invoke<P>(0x4beab0, self, parent, id, 0);
    at<P>(self, 0) = game<P>(0x52d598);
    at<P>(self, 0x90) = parent;
    at<int>(self, 0x84) = 0;
    self[0x88] = 0;
    P resources = gameAbi::slot(gameSlot::resources);
    P font = at<P>(self, 0x8c) = invoke<P>(gameEntry::findBitmapFont, resources, 30008);
    self[0x89] = self[0x8a] = self[0x8b] = 0;
    invoke<char *>(gameEntry::getString, resources, 61, self + 0x94, 30);
    at<int>(self, 0xb2) = invoke<int>(gameEntry::bitmapTextWidth, font, self + 0x94);
    return self;
}
