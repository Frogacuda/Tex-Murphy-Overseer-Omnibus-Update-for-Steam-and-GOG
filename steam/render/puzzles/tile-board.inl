namespace tileBoard {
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
} // namespace tileBoard
