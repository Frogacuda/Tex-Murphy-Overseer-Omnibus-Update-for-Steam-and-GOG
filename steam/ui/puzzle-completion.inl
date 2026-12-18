// The selector has two pages of twelve positions. Redraw the changed
// choice before playing its sound and refreshing the panel.
struct ChoiceRefresh {
    struct Operations {
        void* reserved[0xf4/4];
        void (__thiscall* refresh)(ChoiceRefresh*);
    } *operations;
};

void ChoiceActions::next(DialChoice* choice)
{
    if (++choice->position >= 24) choice->position = 0;
    drawChoice(unsigned(choice));
    playSound(0, waitForSound != 0);
    auto panel = reinterpret_cast<ChoiceRefresh*>(this);
    panel->operations->refresh(panel);
}

void ChoiceActions::previous(DialChoice* choice)
{
    if (--choice->position < 0) choice->position = 23;
    drawChoice(unsigned(choice));
    playSound(0, waitForSound != 0);
    auto panel = reinterpret_cast<ChoiceRefresh*>(this);
    panel->operations->refresh(panel);
}

void PuzzleDialog::runClips()
{
    DoModal();
    if (scriptBytes[0] & 1) {
        playClips();
        playerStorage.changeItem(102, 2);
        playerStorage.changeItem(107, 1);
        awardSmall();
    }
}

void PuzzleDialog::runChoice()
{
    const auto& accepted = reinterpret_cast<unsigned char*>(this)[0x609];
    DoModal();
    if (!accepted) awardSmall();
    finishSmall();
    if (accepted) scriptBytes[0] = 3;
}

void PuzzleDialog::runInventory()
{
    const auto& accepted = reinterpret_cast<unsigned char*>(this)[0x5db];
    DoModal();
    if (!accepted) awardSmall();
    finishSmall();
    reinterpret_cast<RoomTransition*>(this)->updateItems();
    if (accepted) scriptBytes[0] = 3;
}

void PuzzleDialog::runTimed()
{
    DoModal();
    awardLarge();
    finishLarge();
    applyFlags();
    if (scriptBytes[0] & 1) scheduleScriptEvent(2000, 1);
}

#pragma pack(push, 1)
struct TimedPuzzleState {
    unsigned char reserved[0x120b];
    unsigned flags;
};
#pragma pack(pop)

void PuzzleDialog::applyFlags()
{
    const bool all = scriptBytes[0] == 3;
    const auto& flags = reinterpret_cast<const TimedPuzzleState*>(this)->flags;
    if ((flags & 0x20) || all) playerServices.changeItem(47, 1);
    if ((flags & 0x40) || all) playerServices.changeItem(46, 1);
    if ((flags & 0x80) || all) playerServices.changeItem(45, 1);
    if (flags == 0x3ff || all) playerServices.changeItem(44, 1);
}

void PuzzleDialog::runCentered()
{
    windowManager->pointer()->place(leftEdge() + 320, topEdge() + 400);
    DoModal();
    windowManager->KillTimer(this, 1);
}

void PuzzleDialog::activateAtPointer(int key)
{
    if (key == 32 || key == 13) {
        int x, y;
        windowManager->pointer()->position(&x, &y);
        OnLBDown(x, y);
    }
    handleKey(key);
}
