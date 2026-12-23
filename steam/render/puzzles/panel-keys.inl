namespace panelKeys {
using raster::Region;
using views::dispatch;
using views::invoke;

extern "C" void __fastcall LetterPanelKey(P s, void *, int key)
{
    invoke(gameEntry::setFocusCapture, gameAbi::slot(gameSlot::windows), 0, 0);
    P &button = at<P>(s, 0x4e3);
    if (key == VK_SPACE)
    {
        int x, y;
        invoke(gameEntry::readCursorPosition, puzzle::cursor(), &x, &y);
        Region box = at<Region>(button, 0x14);
        if (x >= box.left && x <= box.right && y >= box.top && y <= box.bottom)
            dispatch(s, 0x18, button, 100);
    }
    else if (key == VK_RETURN)
        dispatch(s, 0x18, invoke<P>(gameEntry::dialogItem, s, 2227), 100);
    else if (key == VK_TAB)
    {
        dispatch(button, 0xac);
        invoke(0x4c48f5, s, key);
        button = at<P>(gameAbi::slot(gameSlot::windows), 8);
        if (button && at<P>(button, 0x30) == s)
            invoke(gameEntry::positionGamePointer, puzzle::cursor(),
                   at<int>(button, 0x14) + (abs(at<int>(button, 0x1c) - at<int>(button, 0x14)) + 1) / 2,
                   at<int>(button, 0x18) + (abs(at<int>(button, 0x20) - at<int>(button, 0x18)) + 1) / 2);
    }
    else if (key == VK_ESCAPE)
        invoke(gameEntry::endDialog, s, 0);
    else if (unsigned(key) < 256 && isalpha(key))
        invoke(0x4c48f5, s, key);
    invoke(0x440bb1, s, key);
    invoke(gameEntry::setFocusCapture, gameAbi::slot(gameSlot::windows), s, 1);
    dispatch(s, 0xac);
}

extern "C" void __fastcall PasswordPanelMessage(P s, void *, P button, int event)
{
    int id = at<int>(button, 0x24), &count = at<int>(s, 0x4e7);
    char *input = reinterpret_cast<char *>(s + 0x4eb);
    if (id == 1 || id == 2)
    {
        if (event == 100)
            invoke(gameEntry::endDialog, s, 0);
        return;
    }
    if (id == 2227)
    {
        count = 0;
        bool correct = translation::answer(540, reinterpret_cast<char *>(s + 0x111), input);
        int response = correct ? at<int>(s, 0x514) : at<int>(s, 0x518);
        if (response >= 0)
        {
            BYTE red[] = {0, 0, 255};
            auto wait = game<void(__cdecl *)(int, int)>(gameEntry::waitPuzzleInput);
            for (int n = 0; n < (correct ? 1 : 7); ++n)
            {
                if (n)
                {
                    invoke(0x440c9f, s, at<P>(s, 0x1bd));
                    wait(170, 2);
                }
                invoke(0x440ecf, s, at<P>(s, 0x1bd), response, at<P>(s, 0x4df), red, 0);
                wait(correct ? 2000 : 170, 2);
            }
        }
        if (correct)
        {
            *game<P>(0x5677f7) = 1;
            invoke(gameEntry::endDialog, s, 0);
            return;
        }
    }
    else if (id != 2226)
    {
        if (id >= 2200 && id <= 2225 && count < 19)
        {
            input[count++] = char('A' + id - 2200);
            dispatch(at<P>(s, 0x1bd), 0xb4);
        }
        return;
    }
    count = 0;
    memset(input, 0, 21);
    invoke(0x440c9f, s, at<P>(s, 0x1bd));
    at<int>(s, 0x500) = 0;
}
} // namespace panelKeys
