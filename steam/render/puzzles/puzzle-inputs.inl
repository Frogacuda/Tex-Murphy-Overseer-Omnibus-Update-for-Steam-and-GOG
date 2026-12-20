namespace puzzleInputs
{
using raster::Region;
using views::dispatch;
using views::invoke;
extern "C" void __fastcall SetupCaptionPair(P s, void *, P owner, P normal, P active)
{
    at<P>(s, 0x10) = owner;
    at<P>(s, 0xc) = normal;
    at<P>(s, 0x8) = active;
    char label[80];
    invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), 50, label, 80);
    int x = at<int>(s, 0xfa) +
            (abs(at<int>(s, 0x102) - at<int>(s, 0xfa)) + 1 - invoke<int>(gameEntry::bitmapTextWidth, at<P>(s, 0xe6), label)) / 2;
    for (P canvas : {normal, active})
    {
        // Black is the text key. Restore the artwork key after lettering.
        at<Pixel>(canvas, 0xd4) = actionIcons::rgb(canvas, 0, 0, 0);
        controlPaint::enableTransparency(canvas);
        at<P>(canvas, 0x64) = at<P>(s, 0xe6);
        actionIcons::rgb(canvas, 224, 224, 224);
        invoke(gameEntry::copyBitmapText, canvas, x, at<int>(s, 0xfe) - 20, label);
        at<Pixel>(canvas, 0xd4) = actionIcons::rgb(canvas, 252, 0, 252);
    }
    memset(s + 0x1c, 255, 13);
}

template<class Visit>
static void visitTravelPlaces(P s, Visit mark)
{
    P list = game<P>(0x56872b);
    int start = at<short>(list, 2), count = at<short>(list, 0);
    if (start < 0 || unsigned(count) > travelList::flags) count = 0;
    for (int n = start; n >= 0 && n < count && n - start < at<int>(s, 0xd6); ++n)
    {
        int place = travelList::place(game<P>(0x53b2b0), at<short>(list, 10 + 2*n));
        if (place >= 0) mark(place);
    }
    if (at<int>(s, 0xd2) < 0)
        return;
    P nearby = at<P>(game<P>(0x53b128), 4 * game<P>(0x53b13c)[9 * at<int>(s, 0xd2)]);
    for (int j = 0; j < 6 && nearby[j] != 255; ++j)
        mark(nearby[j]);
}

extern "C" void __fastcall LoadTravelFlags(P s, void *)
{
    P archive = invoke<P>(gameEntry::openGameArchive, gameAbi::slot(gameSlot::packReader), game<P>(0x53b3fc), 0);
    invoke(0x42736c, s);
    visitTravelPlaces(s, [&](int place) {
        if (place != 255) invoke(0x4270b2, s, int(game<P>(0x53b139)[9*place]));
    });
    invoke(gameEntry::closeStream, gameAbi::slot(gameSlot::packReader), archive);
}

extern "C" void __fastcall UpdateTravelFlags(P s, void *)
{
    for (int j = 0; j < 15; ++j)
    {
        auto &flags = s[0x33 + 11 * j];
        if (!(flags & 2))
            flags &= 0xfe;
    }
    visitTravelPlaces(s, [&](int place) {
        if (place == 255) return;
        if (P flag = invoke<P>(0x4269b9, s, int(game<P>(0x53b139)[9*place])))
            flag[10] |= 1;
    });
}

extern "C" void __fastcall CenterPuzzleButton(P s, void *)
{
    P button = invoke<P>(gameEntry::dialogItem, s, 1), label = dispatch<P>(button, 0xcc), font = at<P>(s, 0x540);
    int x = at<int>(button, 0x14) - at<int>(s, 0x14) +
            (abs(at<int>(button, 0x1c) - at<int>(button, 0x14)) + 1 - invoke<int>(gameEntry::bitmapTextWidth, font, label)) / 2;
    int y = at<int>(button, 0x18) - at<int>(s, 0x18) +
            (abs(at<int>(button, 0x20) - at<int>(button, 0x18)) + 1 - at<unsigned short>(font, 0x13)) / 2;
    for (P canvas : {at<P>(s, 0x101), at<P>(s, 0x105)})
    {
        at<P>(canvas, 0x64) = font;
        actionIcons::rgb(canvas, s[0x12d], s[0x12e], s[0x12f]);
        invoke(0x4a79d7, canvas, x, y, label);
    }
}

extern "C" void __fastcall PuzzleShortcut(P s, void *, int key)
{
    if (key == VK_ESCAPE)
    {
        invoke(gameEntry::endDialog, s, 0);
        return;
    }
    if (key == VK_LEFT || key == VK_RIGHT)
    {
        P current = at<P>(s, 0x544);
        if (current && current[34])
            invoke(0x434f3e, s, key == VK_LEFT ? -current[34] : int(current[34]));
        return;
    }
    if (key != VK_F4 && !(key == VK_F1 && at<int>(s, 0x138)))
        return;
    int x = 0, y = 0;
    if (at<P>(s, 0x544))
    {
        invoke(gameEntry::readCursorPosition, puzzle::cursor(), &x, &y);
        invoke(gameEntry::showGamePointer, puzzle::cursor());
        invoke(0x4d4eee, puzzle::cursor());
    }
    int state = at<int>(gameAbi::slot(gameSlot::windows), 8);
    invoke(0x4c7ff1, gameAbi::slot(gameSlot::windows), 0, -1);
    if (key == VK_F1)
        invoke(gameEntry::showHelpRecord, gameAbi::slot(gameSlot::helpHistory), s, at<int>(s, 0x138));
    else
        game<void(__cdecl *)()>(gameEntry::showHintPrompt)();
    invoke(0x4c807f, gameAbi::slot(gameSlot::windows), 0, -1);
    at<int>(gameAbi::slot(gameSlot::windows), 8) = state;
    if (at<P>(s, 0x544))
    {
        invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
        dispatch(s, 0x3c, x, y);
    }
}

extern "C" void __fastcall DigitLockMessage(P s, void *, P button, int event)
{
    int id = at<int>(button, 0x24), &offset = at<int>(s, 0x4e4);
    P digits = s + 0x4db;
    if (id == 1 || id == 2)
    {
        if (event == 100)
            invoke(gameEntry::endDialog, s, 0);
        return;
    }
    if (id == 0x7fa)
    {
        offset = 0;
        if (!memcmp(digits, game<P>(0x53c550), 3))
            return;
        memset(digits, '0', 9);
    }
    else
    {
        if (event != 100 || id < 2200 || id > 2202)
            return;
        auto &digit = digits[offset + id - 2200];
        if (++digit > '9')
            digit = '0';
        if (memcmp(digits + offset, s + 0x111 + offset, 3))
            return;
        if (offset == 6)
        {
            *game<P>(0x5677f7) = 1;
            invoke(gameEntry::endDialog, s, 0);
            return;
        }
        offset += 3;
        invoke(0x4393ac, s);
        memset(digits + offset, '0', 3);
    }
    for (int j = 0; j < 3; ++j)
    {
        P control = invoke<P>(gameEntry::dialogItem, s, 2200 + j);
        at<P>(control, 0x8c) = at<P>(s, 0x139);
        invoke(gameEntry::drawPressButton, control, 1);
    }
    invoke(gameEntry::playPatternCue, s, 0, 0);
}
} // namespace puzzleInputs
