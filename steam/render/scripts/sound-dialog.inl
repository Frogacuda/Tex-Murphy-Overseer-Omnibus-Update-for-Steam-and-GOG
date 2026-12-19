namespace soundDialog
{
struct Channel {
    int id, x, checkbox;
    unsigned control, art, volume, enabled;
};
constexpr Channel channels[] = {
    {2600, 62,  2301, 0x149, 0x119, 0x101, 0x105},
    {2601, 193, 2303, 0x14d, 0x125, 0x1d, 0x21},
    {2603, 286, 2302, 0x15d, 0x131, 0x2d, 0x25},
    {2602, 570, 2304, 0x155, 0x13d, 0x81, 0x85}
};
static void setCheck(P self, const Channel &channel, P settings)
{
    if (P checkbox = views::invoke<P>(gameEntry::dialogItem, self, channel.checkbox))
        views::invoke(0x4d79f2, checkbox, at<int>(settings, channel.enabled));
}
}

extern "C" void __fastcall CloseSoundDialog(P self, void *)
{
    at<P>(self, 0) = game<P>(0x52de28);
    for (unsigned slot : {0x15d, 0x155, 0x159, 0x14d, 0x149})
        puzzle::dispose(at<P>(self, slot), 0x9c);
    for (int i = 0; i < 14; ++i) puzzle::dispose(at<P>(self, 0x111 + i * 4));
    views::invoke(0x4c21e5, self);
}

extern "C" void __fastcall CreateSoundControls(P self, void *)
{
    using views::invoke;
    P settings = gameAbi::slot(gameSlot::settings);
    for (auto &channel : soundDialog::channels) {
        P storage = views::allocate(0xf1);
        if (!storage) continue;
        P slider = invoke<P>(0x4dc110, storage, channel.x, 183, 18, 194, self, channel.id, 0);
        at<P>(self, channel.control) = slider;
        invoke(0x4dc510, slider, 0, 109, 10);
        invoke(0x4dc6e8, slider, 100 - at<int>(settings, channel.volume));
        invoke(0x4df464, slider, at<P>(self, channel.art), 2, at<P>(self, channel.art + 4), -13,
               at<P>(self, channel.art + 8), 2, at<P>(self, 0x115), 0);
        if (channel.id != 2603) soundDialog::setCheck(self, channel, settings);
    }
    // AudioInit populates the styled list from the current outputs.
    if (P storage = views::allocate(0xe4)) {
        P list = invoke<P>(gameEntry::initListControl, storage, 394, 192, 150, 186, self, 2502, 0);
        at<P>(self, 0x159) = list;
        invoke(0x499b7d, self, list);
        at<int>(list, 0x2c) |= 1;
    }
    views::centerDialog(self);
}

extern "C" void __fastcall ResetSoundControls(P self, void *)
{
    P settings = gameAbi::slot(gameSlot::settings);
    P defaults = gameAbi::slot(gameSlot::defaults);
    for (auto &channel : soundDialog::channels) {
        at<int>(settings, channel.volume) = at<int>(defaults, channel.volume);
        at<int>(settings, channel.enabled) = at<int>(defaults, channel.enabled);
        if (P slider = at<P>(self, channel.control))
            views::invoke(0x4dc6e8, slider, 100 - at<int>(settings, channel.volume));
        if (channel.id != 2603) soundDialog::setCheck(self, channel, settings);
    }
}

extern "C" void __fastcall SoundControlCommand(P self, void *, P sender, int event)
{
    int id = at<int>(sender, 0x24);
    P owner = at<P>(self, 0x10d);
    P settings = gameAbi::slot(gameSlot::settings);
    switch (id) {
    case 1: case 2:
        MenuFinish(owner, nullptr, id == 2);
        views::invoke(gameEntry::endDialog, self, 0);
        return;
    case 9: views::dispatch(self, 0x14); return;
    case 2048: ResetSoundControls(self, nullptr); return;
    case 2502:
        if (event == 500) {
            int row = views::invoke<int>(gameEntry::currentSelection, sender);
            if (row < 0) return;
            char name[81]{};
            views::invoke(0x4e5439, sender, row, name, 80);
            memcpy(settings + 0x89, name, strlen(name) + 1);
            at<int>(owner, 0x70) = 1;
        }
        return;
    }
    for (auto &channel : soundDialog::channels) {
        if (id == channel.id)
            at<int>(settings, channel.volume) = 100 - at<int>(at<P>(self, channel.control), 0xc8);
        if (id == channel.checkbox) at<int>(settings, channel.enabled) = sender[0x84];
    }
}

extern "C" void __fastcall PaintSoundDialog(P self, void *)
{
    using views::invoke;
    P canvas = invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), P{});
    int x = at<int>(self, 0x14), y = at<int>(self, 0x18);
    at<Pixel>(canvas, 0xd4) = actionIcons::rgb(canvas, 252, 0, 252);
    canvas[0x5e] |= 8;
    SelectCanvasRaster(canvas, nullptr, canvas[0x5e] >> 4, -1);
    invoke(0x4c23ed, self);
    actionIcons::rgb(canvas, 16, 16, 16);
    int saved = at<int>(canvas, 0x58);
    at<int>(canvas, 0x58) = 0;
    for (int i = 0; i < 3; ++i)
        invoke(gameEntry::drawCanvasRectangle, canvas, x + 19 + i, y + 129 + i, x + 622 - i, y + 419 - i);
    at<int>(canvas, 0x58) = saved;
    for (int column : {123, 372}) {
        for (int i = 0; i < 3; ++i) {
            at<int>(canvas, 0x4c) = x + column + i;
            at<int>(canvas, 0x50) = y + 129;
            invoke(gameEntry::canvasLineTo, canvas, x + column + i, y + 419);
        }
    }
    invoke(0x44492b, at<P>(self, 0x10d));
    invoke(gameEntry::finishWindowPaint, puzzle::manager());
}
