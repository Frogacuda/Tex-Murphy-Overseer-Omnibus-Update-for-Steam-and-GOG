namespace boardAndSave
{
using raster::Region;
using views::dispatch;
using views::invoke;

static int horizontalOffset(P target, P tile)
{
    return at<int>(target, 0x18) - at<int>(tile, 8) -
           (abs(at<int>(tile, 0x10) - at<int>(tile, 8)) + 1) / 2;
}

extern "C" int __fastcall OrderBoardTiles(P s, void *, int ascending)
{
    // The gap sequence and strict comparisons preserve draw order for ties.
    P tiles[54];
    int count = 0;
    for (P p = at<P>(s, 0x10a0); p; p = at<P>(p, 0x32)) {
        if (count == 54) return 0;
        tiles[count++] = p;
    }
    bool changed = false;
    for (int gap = (count+1)/2; gap; gap = (gap+1)/2) {
        for (int i = 0; i+gap < count; ++i) {
            int a = at<int>(tiles[i], 0x14), b = at<int>(tiles[i+gap], 0x14);
            if (ascending == 1 ? b < a : b > a) {
                std::swap(tiles[i], tiles[i+gap]);
                changed = true;
            }
        }
        if (gap == 1) break;
    }
    if (changed) {
        at<P>(s, 0x109c) = at<P>(s, 0x10a0) = nullptr;
        for (int i = 0; i < count; ++i) invoke(0x432d6b, s, tiles[i]);
        at<P>(s, 0x10a4) = at<P>(s, 0x109c);
    }
    return changed;
}

extern "C" void __fastcall AlignBoardTiles(P s, void *)
{
    invoke(gameEntry::initializeBoardPieces, s);
    int tolerance = at<int>(s, 0x115);
    for (int i = 0; i < at<int>(s, 0x119); ++i) {
        P tile = s + 0x548 + 58*i;
        dispatch(s, 0xe0, tile);
        auto &bounds = at<Region>(tile, 8);
        int x = horizontalOffset(tile, tile), y = at<int>(tile, 0x1c) - bounds.bottom;
        if (abs(x) > tolerance || abs(y) > tolerance) continue;
        bounds.left += x;
        bounds.right += x;
        bounds.top += y;
        bounds.bottom += y;
    }
}

extern "C" int __fastcall CheckTileSequence(P s, void *)
{
    constexpr BYTE solution[] = {40,47,4,9,23,57};
    P last = at<P>(s, 0x109c);
    if (OrderBoardTiles(s, nullptr, 1)) invoke(0x434ad0, s, last);
    int tolerance = at<int>(s, 0x115);
    int count = at<int>(s, 0x119);
    if (count != sizeof(solution)) return 0;
    for (int i = 0; i < count; ++i) {
        P tile = s + 0x548 + 58*i;
        if (abs(horizontalOffset(tile, tile)) > tolerance ||
            abs(at<int>(tile, 0x1c) - at<int>(tile, 0x14)) > tolerance ||
            tile[32] != solution[i]) return 0;
    }
    *game<BYTE *>(0x5677f7) = 1;
    return 1;
}

extern "C" void __fastcall NearestOpenTarget(P s, void *, P piece)
{
    int best = 9999;
    for (int i = 0; i < at<int>(s, 0x53c) && i < 256; ++i) {
        if (s[0x120b+i/8] & (1u << (i%8))) continue;
        int x = at<short>(s, 0x13c + 4*i), y = at<short>(s, 0x13e + 4*i);
        int dx = abs(x-at<int>(piece, 8)), dy = abs(y-at<int>(piece, 12));
        int distance = std::max(dx,dy) + std::min(dx,dy)/4;
        if (distance >= best) continue;
        best = distance;
        at<int>(piece, 0x18) = x;
        at<int>(piece, 0x1c) = y;
        piece[32] = BYTE(i);
    }
}

extern "C" Region *__fastcall RailBounds(P, void *, Region *out, Region a, Region b)
{
    *out = {std::min(a.left, b.left), std::max(a.top, b.top),
            std::max(a.right, b.right), std::max(a.bottom, b.bottom)};
    return out;
}
extern "C" void __fastcall SettleBoardPiece(P s, void *)
{
    P &held = at<P>(s, 0x544);
    if (!held)
        return;
    dispatch(s, 0xe0, held);
    auto distance = [&](P tile) { return horizontalOffset(held, tile); };
    int tolerance = at<int>(s, 0x115);
    if (abs(distance(held)) > tolerance || abs(at<int>(held, 0x1c) - at<int>(held, 0x14)) > tolerance)
        return;
    BYTE targets[1024];
    memcpy(targets, s + 0x13c, sizeof targets);
    for (int attempt = 0; attempt <= 256; ++attempt)
    {
        bool occupied = false;
        for (int n = 0; n < at<int>(s, 0x119); ++n)
        {
            P tile = s + 0x548 + 58 * n;
            if (tile != held && !distance(tile) && at<int>(held, 0x1c) == at<int>(tile, 0x14))
            {
                occupied = true;
                break;
            }
        }
        if (!occupied)
        {
            invoke(0x4355a0, s);
            break;
        }
        P target = s + 0x13c + 4 * held[32];
        at<short>(target, 0x0) = at<short>(target, 0x2) = -1000;
        at<int>(s, 0x115) = 1000;
        dispatch(s, 0xe0, held);
    }
    memcpy(s + 0x13c, targets, sizeof targets);
    at<int>(s, 0x115) = tolerance;
}

extern "C" int __fastcall ReadMovieSequence(P s, void *, const char *file, int mode)
{
    invoke(0x48de01, s);
    using Load = int(__cdecl *)(const char *, P *, int *, int);
    int type = game<Load>(0x4437af)(file, &at<P>(s, 0x90), &at<int>(s, 0x98), 0);
    P record = at<P>(s, 0x90);
    bool convert = type == 10 && (mode == 3 || mode == 6 || mode == 8);
    for (int j = 0; j < at<int>(s, 0x98); ++j, record += at<int>(record, 0x0))
    {
        P out = record + 20;
        for (P src = out; *src; ++src)
        {
            if (*src == 13)
                continue;
            *out++ = (*src == 10 || *src == 9) ? 32 : *src;
        }
        *out = 0;
        if (convert)
        {
            constexpr double scale = 134.54;
            at<int>(record, 0x4) = at<int>(record, 0x4) > 1 ? int(at<int>(record, 0x4) * scale) : 1;
            if (at<int>(record, 0x8) != -1)
                at<int>(record, 0x8) = int(at<int>(record, 0x8) * scale);
        }
    }
    if (type != 10 && type != 11)
    {
        at<P>(s, 0x90) = nullptr;
        at<int>(s, 0x98) = 0;
    }
    return type;
}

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
        bool correct = !_stricmp(reinterpret_cast<char *>(s + 0x111), input);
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

extern "C" int __fastcall CheckQueenBoard(P s, void *)
{
    BYTE rows[8]{}, cols[8]{}, ascending[15]{}, descending[15]{};
    for (int n = 0; n < at<int>(s, 0x119); ++n)
    {
        P piece = s + 0x548 + 58 * n;
        if (abs(at<int>(piece, 0x8) - at<int>(piece, 0x18)) > at<int>(s, 0x115) ||
            abs(at<int>(piece, 0xc) - at<int>(piece, 0x1c)) > at<int>(s, 0x115))
            return 0;
        int row = piece[32] / 8, col = piece[32] % 8;
        if (row >= 8)
            return 0;
        ++rows[row];
        ++cols[col];
        ++ascending[row + col];
        ++descending[col + 7 - row];
    }
    if (!invoke<int>(0x490b76, s, rows, 8) || !invoke<int>(0x490b76, s, cols, 8) ||
        !invoke<int>(0x490b76, s, ascending, 15) || !invoke<int>(0x490b76, s, descending, 15))
        return 0;
    *game<P>(0x5677f7) = 1;
    return 1;
}

extern "C" int __fastcall RestoreSavedProfile(P s, void *)
{
    BYTE header[256]{};
    if (ReadScene(s, nullptr, game<char *>(0x540708), header, 3) == -1)
        return -1;
    header[64] = 0;
    const char *player = reinterpret_cast<const char *>(header + 1);
    if (!strcmp(reinterpret_cast<const char *>(s + 1), player))
        return 0;
    char file[70];
    sprintf_s(file, "%s.plr", player);
    auto load = [&]() { return invoke<int>(0x491972, game<P>(gameSlot::profile), file, game<P>(gameSlot::profile), 1) != -1; };
    auto create = [&](const char *name) {
        invoke(0x44654e, game<P>(gameSlot::profile), name, int(header[0xde]));
        invoke(0x491c7f, s);
    };
    auto select = [](const char *name) { memcpy(gameAbi::slot(gameSlot::settings) + 0xd9, name, strlen(name) + 1); };
    if (load())
        select(player);
    else
    {
        create(player);
        select(player);
        if (!load())
        {
            create("player00");
            select("player00");
        }
    }
    return 0;
}
} // namespace boardAndSave
