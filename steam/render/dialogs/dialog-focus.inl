extern "C" void __fastcall ImageMenuKey(P self, void *, int key)
{
    views::menuKey(self, key, 0x109, views::FocusPoint::Center);
}

extern "C" void __fastcall SliderMenuKey(P self, void *, int key)
{
    views::menuKey(self, key, 0x101, views::FocusPoint::Option);
}

extern "C" void __fastcall SoundMenuKey(P self, void *, int key)
{
    views::menuKey(self, key, 0x10d, views::FocusPoint::Sound);
}

extern "C" void __fastcall SequenceDialogKey(P self, void *, int key)
{
    if (key == VK_TAB) views::tabToControl(self, views::FocusPoint::Center);
    else if (key == VK_ESCAPE) views::invoke(gameEntry::endDialog, self, 0);
    else {
        views::invoke(0x440bb1, self, key);
        if (game<int(__cdecl *)(int)>(0x5190b0)(key)) views::invoke(0x4c48f5, self, key);
    }
}

extern "C" void __fastcall VideoPageKey(P page, void *, int key)
{
    views::menuKey(page, key, 0x109, views::FocusPoint::Center);
}
