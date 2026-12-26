namespace tileBoard {
using raster::Region;
using views::dispatch;
using views::invoke;

static int horizontalOffset(P target, P tile)
{
    const auto &box = pieces::info(tile).bounds;
    return pieces::info(target).x - box.left - (abs(box.right - box.left) + 1) / 2;
}

extern "C" int __fastcall OrderBoardTiles(P s, void *, int ascending)
{
    // The gap sequence and strict comparisons preserve draw order for ties.
    P tiles[54];
    int count = 0;
    for (P p = pieces::first(s); p; p = pieces::info(p).next) {
        if (count == 54) return 0;
        tiles[count++] = p;
    }
    bool changed = false;
    for (int gap = (count+1)/2; gap; gap = (gap+1)/2) {
        for (int i = 0; i+gap < count; ++i) {
            int a = pieces::info(tiles[i]).bounds.bottom, b = pieces::info(tiles[i+gap]).bounds.bottom;
            if (ascending == 1 ? b < a : b > a) {
                std::swap(tiles[i], tiles[i+gap]);
                changed = true;
            }
        }
        if (gap == 1) break;
    }
    if (changed) {
        pieces::last(s) = pieces::first(s) = nullptr;
        for (int i = 0; i < count; ++i) gameUI::appendPiece(s, tiles[i]);
        at<P>(s, 0x10a4) = pieces::last(s);
    }
    return changed;
}

extern "C" void __fastcall AlignBoardTiles(P s, void *)
{
    invoke(gameEntry::initializeBoardPieces, s);
    int tolerance = pieces::tolerance(s);
    for (int i = 0; i < pieces::count(s); ++i) {
        P tile = pieces::item(s,i);
        dispatch(s, 0xe0, tile);
        auto &bounds = pieces::info(tile).bounds;
        int x = horizontalOffset(tile, tile), y = pieces::info(tile).y - bounds.bottom;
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
    P last = pieces::last(s);
    if (OrderBoardTiles(s, nullptr, 1)) invoke(0x434ad0, s, last);
    int tolerance = pieces::tolerance(s);
    int count = pieces::count(s);
    if (count != sizeof(solution)) return 0;
    for (int i = 0; i < count; ++i) {
        P tile = pieces::item(s,i);
        if (abs(horizontalOffset(tile, tile)) > tolerance ||
            abs(pieces::info(tile).y - pieces::info(tile).bounds.bottom) > tolerance ||
            pieces::info(tile).index != solution[i]) return 0;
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
        int dx = abs(x-pieces::info(piece).bounds.left), dy = abs(y-pieces::info(piece).bounds.top);
        int distance = std::max(dx,dy) + std::min(dx,dy)/4;
        if (distance >= best) continue;
        best = distance;
        pieces::info(piece).x = x;
        pieces::info(piece).y = y;
        pieces::info(piece).index = BYTE(i);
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
    P &held = pieces::held(s);
    if (!held)
        return;
    dispatch(s, 0xe0, held);
    auto distance = [&](P tile) { return horizontalOffset(held, tile); };
    int tolerance = pieces::tolerance(s);
    if (abs(distance(held)) > tolerance || abs(pieces::info(held).y - pieces::info(held).bounds.bottom) > tolerance)
        return;
    BYTE targets[1024];
    memcpy(targets, s + 0x13c, sizeof targets);
    for (int attempt = 0; attempt <= 256; ++attempt)
    {
        bool occupied = false;
        for (int n = 0; n < pieces::count(s); ++n)
        {
            P tile = pieces::item(s,n);
            if (tile != held && !distance(tile) && pieces::info(held).y == pieces::info(tile).bounds.bottom)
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
        P target = s + 0x13c + 4 * pieces::info(held).index;
        at<short>(target, 0x0) = at<short>(target, 0x2) = -1000;
        pieces::tolerance(s) = 1000;
        dispatch(s, 0xe0, held);
    }
    memcpy(s + 0x13c, targets, sizeof targets);
    pieces::tolerance(s) = tolerance;
}
} // namespace tileBoard
