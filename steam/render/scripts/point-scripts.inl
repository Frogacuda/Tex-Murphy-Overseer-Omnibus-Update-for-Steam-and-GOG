namespace pointScripts
{
using raster::Region;
using views::dispatch;
using views::invoke;
extern "C" void __fastcall BuyScriptPoints(P s, void *)
{
    auto &balance = *game<short *>(0x56773b);
    int required = invoke<short>(0x414423, s);
    if (balance < required)
    {
        int amount = ((required - balance + 499) / 500) * 500;
        int price = *game<P>(0x567691) == 1 ? amount * 2 : amount;
        char message[112]{};
        invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), 8, message, 100);
        // The two fields belong to this invocation, never cache stack pointers.
        char *first = strchr(message, '*');
        char *second = first ? strchr(first + 1, '*') : nullptr;
        auto put = [](char *field, int value) {
            char digits[16];
            sprintf_s(digits, "%d", value);
            memset(field, ' ', 4);
            memcpy(field, digits, strlen(digits));
        };
        put(first ? first : message, price);
        put(second ? second : message + 10, amount);
        if (invoke<int>(gameEntry::windowMessageDialog, at<P>(gameAbi::slot(gameSlot::windows), 4), message, game<P>(0x53d88c), 4) == 6)
        {
            *game<short *>(0x56773d) -= short(price);
            balance += short(amount);
            *game<P>(0x569631) = 1;
        }
    }
    P &pc = at<P>(s, 0x14);
    pc = balance >= required ? at<P>(s, 0x10) + at<WORD>(pc, 0) : pc + 2;
}

extern "C" void __fastcall ShowScoreSummary(P, void *)
{
    char message[768]{}, title[50]{}, part[100]{};
    invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), 88, message, 300);
    invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), 87, title, 50);
    auto append = [&](int id) {
        invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), id, part, 100);
        strcat_s(message, part);
    };
    bool hard = *game<P>(0x567691) != 0;
    append(hard ? 7001 : 7000);
    append(89);
    sprintf_s(part, game<const char *>(0x53d890), *game<short *>(0x56773d));
    strcat_s(message, part);
    append(90);
    sprintf_s(part, game<const char *>(0x53d894), hard ? 4000 : 1500);
    strcat_s(message, part);
    append(91);
    invoke(gameEntry::windowMessageDialog, at<P>(gameAbi::slot(gameSlot::windows), 4), message, title, 2);
}

extern "C" void __fastcall ReadLegacyDistanceCue(P s, void *)
{
    // Retail calculated volume and pan into unused locals. Keep the operand
    // reads and scene query. Spatial mixing is owned by the audio engine.
    P &pc = at<P>(s, 0x14);
    ++pc;
    int actor = *pc++;
    invoke<short>(0x414423, s);
    short point[4]{};
    invoke(0x4f4287, gameAbi::slot(gameSlot::scene), actor, point);
}

extern "C" void __fastcall InitializePageControls(P s, void *)
{
    invoke(gameEntry::startPatternDialog, s);
    for (int side : {1, 0})
    {
        P button = invoke<P>(gameEntry::dialogItem, s, 2095 + side);
        invoke(0x4c11eb, button);
        if (at<int>(s, 0xc97) >= 0)
        {
            int width = invoke<int>(gameEntry::bitmapTextWidth, at<P>(s, 0x196), s + (side ? 0xc47 : 0xc65)) + 8;
            dispatch(button, 0xc0, side ? at<int>(button, 0x14) + width - 1 : at<int>(button, 0x1c) - width + 1,
                     at<int>(button, 0x20), side);
        }
        invoke(gameEntry::disableWindow, button);
    }
    if (s[0xc9f] & 1)
    {
        invoke(0x4c801f, gameAbi::slot(gameSlot::windows), s, 0, 500);
        invoke(gameEntry::setFocusCapture, gameAbi::slot(gameSlot::windows), s, 1);
        dispatch(s, 0xac);
    }
    else
    {
        unsigned mode = at<int>(s, 0xc83);
        if (mode <= 3 || mode == 6)
            invoke(gameEntry::paintAnswerPage, s, 0);
        if (mode == 4)
            invoke(0x454fe6, s);
        *game<P>(0x5677f7) = 1;
    }
}

extern "C" void __fastcall WrapDocumentPages(P s, void *)
{
    invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), 28, s + 0xc65, 30);
    invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), 66, s + 0xc47, 30);
    unsigned char text[1504]{};
    int copied = 0;
    game<void(__cdecl *)(int, int, P, int, int *)>(0x48fd30)(at<int>(s, 0xc97), -1, text, 1500, &copied);
    P out = text;
    for (P src = text; src < text + 1500 && *src; ++src, ++out)
    {
        unsigned char ch = *src++;
        if (ch == '\\' && *src == 'r')
        {
            ch = 13;
            ++src;
        }
        *out++ = ch;
    }
    *out = 0;
    using Wrap = char *(__cdecl *)(char *, int, int, char *, int *, P, int);
    int &count = at<int>(s, 0xc93);
    count = 0;
    char *cursor = reinterpret_cast<char *>(text);
    P line = s + 0x4db;
    while (*cursor && count < 100)
    {
        char buffer[1504]{};
        int width;
        char *next = game<Wrap>(gameEntry::wrapMovieCaption)(cursor, 446, 0, buffer, &width, at<P>(s, 0x196), 0);
        size_t length = strlen(buffer) + 1;
        if (line + length > s + 0xab7)
            break;
        at<P>(s, 0xab7 + 4 * count++) = line;
        memcpy(line, buffer, length);
        line += length;
        if (!next || next <= cursor)
            break;
        cursor = next;
    }
    at<int>(s, 0xc8f) = count == 15 ? 0 : std::max(0, (count + 13) / 14 - 1);
    at<int>(s, 0xc9b) = count == 15 ? 15 : 14;
}

extern "C" void __fastcall ChangeWordEntry(P s, void *, P box, int event)
{
    int id = at<int>(box, 0x24);
    if (id == 1 || id == 2)
    {
        if (event == 100)
            invoke(gameEntry::endDialog, s, 0);
        return;
    }
    if (id < 2350 || id > 2354 || event != 600)
        return;
    unsigned char text[27]{};
    invoke(0x4cf9c1, box, text, 26);
    P word = s + 0x577 + 26 * (id - 2350);
    for (int j = 0; j < 26; ++j)
    {
        if (word[j] != text[j])
        {
            invoke(gameEntry::sequenceDialogKey, s, int(text[j]));
            break;
        }
        if (!text[j])
            break;
    }
    memcpy(word, text, 26);
    if (invoke<int>(0x45813e, s))
    {
        *game<P>(0x5677f7) = 1;
        invoke(gameEntry::endDialog, s, 0);
    }
    if (*game<P>(0x5677f7) == 3)
    {
        at<int>(s, 0x98) = at<int>(s, 0x84) = 0;
        s[0x609] = 1;
        memcpy(s + 0x577, s + 0x4f5, 130);
        invoke(0x457309, s);
    }
}
} // namespace pointScripts
