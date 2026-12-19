extern "C" void __fastcall PlayTileCue(P self, void *, int index, int wait)
{
    puzzle::Tile::play(self, index, wait, at<int>(self, 0x7c1));
}
extern "C" void __fastcall PlayPanelCue(P self, void *, int index, int wait)
{
    puzzle::Panel::play(self, index, wait, at<int>(self, 0x11ff));
}
extern "C" void __fastcall PlayPatternCue(P self, void *, int index, int wait)
{
    puzzle::Pattern::play(self, index, wait, at<int>(self, 0x24b));
}

extern "C" void __fastcall CloseSharedImageDialog(P self, void *)
{
    at<P>(self, 0) = game<P>(0x52b690);
    for (int id = 2200; id <= 2202; ++id)
        if (P control = views::invoke<P>(gameEntry::dialogItem, self, id))
            at<P>(control, 0x8c) = nullptr;
    puzzle::dispose(at<P>(self, 0x4f0));
    FinishPatternScreen(self, nullptr);
}

extern "C" void __fastcall CloseItemDialog(P self, void *)
{
    puzzle::beginClose(self, 0x52cfc0);
    if (P font = at<P>(self, 0x4e1)) {
        P resources = gameAbi::slot(gameSlot::resources);
        views::invoke(0x4da52a, resources, font);
        views::invoke(0x4da781, resources, font);
    }
    if (*game<P>(0x5677f7) & 1) views::invoke(0x446641, game<P>(gameSlot::profile), 52, 1);
    FinishPatternScreen(self, nullptr);
}

extern "C" void __fastcall CloseLockedDecoder(P self, void *)
{
    for (unsigned offset : {0x10, 0x1e, 0x1a})
        puzzle::Bank{}.free(at<P>(self, offset));
    DeleteCriticalSection(&at<CRITICAL_SECTION>(self, 0x22));
    views::invoke(0x49fcd0, self);
}
