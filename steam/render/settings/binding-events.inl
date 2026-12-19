namespace bindings
{
static P row(P dialog, int index) { return dialog + 0x113 + 11 * index; }
static P keys(P dialog) { return at<P>(dialog, 0x101) + 0x4c; }

static void refresh(P dialog)
{
    views::invoke(0x4596ff, dialog);
    for (int i = 0; i < at<int>(dialog, 0x1f3); ++i) {
        P entry = row(dialog, i);
        if (entry[10]) views::dispatch(at<P>(entry, 0), 0xb4);
        entry[10] = 0;
    }
}

static void finish(P dialog, bool cancel)
{
    MenuFinish(at<P>(dialog, 0x101), nullptr, cancel);
    views::invoke(gameEntry::endDialog, dialog, 0);
}
}

extern "C" void __fastcall BindingDialogKey(P self, void *, int key)
{
    views::menuKey(self, key, 0x101, views::FocusPoint::Center);

}

extern "C" void __fastcall ChangeBinding(P self, void *, int key)
{
    if (key == VK_F1) views::dispatch(self, 0x14);
    int index = at<int>(self, 0x1ef);
    if (index < 0 || index >= at<int>(self, 0x1f3) || key <= 7 || key >= 0xe0 ||
        (key >= VK_PRINT && key <= VK_SNAPSHOT) || (key >= VK_LWIN && key <= VK_APPS) ||
        (key >= VK_F1 && key <= VK_SCROLL)) return;
    P entry = bindings::row(self, index);
    at<int>(entry, 4) = key;
    bindings::keys(self)[index] = static_cast<unsigned char>(key);
    views::invoke(0x459aeb, self, entry);
    bindings::refresh(self);
}

extern "C" void __fastcall ResetBindings(P self, void *)
{
    P keys = bindings::keys(self);
    views::invoke(0x446222, game<P>(gameSlot::profile), keys);
    for (int i = 0; i < at<int>(self, 0x1f3); ++i) {
        P entry = bindings::row(self, i);
        if (keys[i] == at<int>(entry, 4)) continue;
        at<int>(entry, 4) = keys[i];
        entry[8] = 1;
        views::invoke(0x459aeb, self, entry);
    }
    bindings::refresh(self);
}

extern "C" void __fastcall BindingCommand(P self, void *, P sender, int)
{
    switch (at<int>(sender, 0x24)) {
    case 1:
        if (!views::invoke<int>(0x459b49, self)) bindings::finish(self, false);
        break;
    case 2: bindings::finish(self, true); break;
    case 9: views::dispatch(self, 0x14); break;
    case 2048: ResetBindings(self, nullptr); break;
    }
    if (views::dispatch<int>(sender, 0x98) == 4) {
        if (sender[0x90]) views::invoke(gameEntry::dropCapture, sender);
        views::dispatch(self, 0xac);
    }
}
