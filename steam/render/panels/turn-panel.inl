namespace turnPanel {
using views::invoke;
using views::dispatch;
using raster::Region;
static void marker(P s, int row, bool right, bool present)
{
    if (unsigned(row) >= 8) return;
    int base = right ? 0x135f : 0x1343;
    int x = right ? 568 : 390, y = 270 + row*20;
    Region rect = at<Region>(s, base+4);
    if (rect.left > rect.right) std::swap(rect.left, rect.right);
    if (rect.top > rect.bottom) std::swap(rect.top, rect.bottom);
    Region frame = rect;
    int shift = rect.height()*s[base+20+row];
    frame.top += shift;
    frame.bottom += shift;
    for (int offset : {0x101, 0x105})
        invoke(gameEntry::copyCanvasRegion, at<P>(s, offset), x, y, at<P>(s, base), frame);
    if (present) {
        controlPaint::Paint paint(nullptr);
        rect.left += x;
        rect.right += x;
        rect.top += y;
        rect.bottom += y;
        invoke(gameEntry::copyCanvasRegion, paint.canvas, x+at<int>(s, 20), y+at<int>(s, 24), at<P>(s, 0x101), rect);
    }
}

extern "C" void __fastcall LeftTurnMarker(P s, void *, int row, int present)
{
    marker(s, row, false, present != 0);
}
extern "C" void __fastcall RightTurnMarker(P s, void *, int row, int present)
{
    marker(s, row, true, present != 0);
}

extern "C" void __fastcall RefreshTurnPanel(P s, void *, int present)
{
    constexpr int order[] = {5,1,6,2,3,0,7,4};
    auto rows = game<int *>(0x539450);
    Pixel color{};
    for (int offset : {0x101, 0x105}) {
        P canvas = at<P>(s, offset);
        at<int>(canvas, 0x58) = 1;
        dispatch(canvas, 0x28, &color, 0, 0, 0);
        for (int i = 0; i < 8; ++i)
            invoke(gameEntry::drawCanvasRectangle, canvas, 433, rows[i], 565, rows[i]+17);
        at<P>(canvas, 0x64) = at<P>(s, 0x540);
    }
    short *stream = at<short *>(s, 0x1337);
    int mask = at<int>(s, 0x137b) = *stream++;
    short targets[8]{};
    for (int i = 0; i < 8; ++i)
        if (mask & (1 << i)) targets[i] = *stream++;
    for (int row = 0; row < 8; ++row) {
        P entry = s + 0x137f + 13*row;
        int id = at<int>(entry, 0) = order[row];
        int label = id == 4 && (mask & 0x100) ? 8 : id;
        bool active = (mask & (1 << id)) != 0;
        s[0x1357+row] = s[0x1373+row] = active;
        marker(s, row, false, false);
        marker(s, row, true, false);
        if (active) {
            at<int>(entry, 4) = label;
            at<int>(entry, 8) = targets[id];
        } else if (entry[12] == 2) continue;
        entry[12] = active;
        int shade = active ? 224 : 64;
        for (int offset : {0x101, 0x105}) {
            P canvas = at<P>(s, offset);
            dispatch(canvas, 0x28, &color, shade, shade, shade);
            invoke(gameEntry::copyBitmapText, canvas, 476, rows[row]+1, at<P>(s, 0x155b+4*label));
        }
    }
    if (present) {
        controlPaint::Paint paint(nullptr);
        Region rect = *game<Region *>(0x563920);
        if (rect.left > rect.right) std::swap(rect.left, rect.right);
        if (rect.top > rect.bottom) std::swap(rect.top, rect.bottom);
        invoke(gameEntry::copyCanvasRegion, paint.canvas, rect.left+at<int>(s,20), rect.top+at<int>(s,24), at<P>(s,0x105), rect);
    }
}

extern "C" void __fastcall InitTurnBoard(P s, void *)
{
    boardAndSave::AlignBoardTiles(s, nullptr);
    boardAndSave::OrderBoardTiles(s, nullptr, 1);
    P font = at<P>(s, 0x540);
    P start = at<P>(s, 0x1537), text = start;
    for (int i = 0; i < 12 && start && *start; ++i) {
        if (!*text) text = start;
        P tile = at<P>(s, 0x10dd+4*i);
        at<P>(tile, 0x64) = font;
        auto &flags = at<unsigned short>(tile, 0x5e);
        flags |= 8;
        SelectCanvasRaster(tile, nullptr, (flags >> 4) & 15, -1);
        Pixel color{};
        at<Pixel>(tile, 0xd4) = *dispatch<Pixel *>(tile, 0x28, &color, 252, 0, 252);
        dispatch(tile, 0x28, &color, 0, 0, 0);
        char letter[] = {char(*text++), 0};
        int width = invoke<int>(0x4b6fe5, font, BYTE(letter[0]));
        invoke(gameEntry::copyBitmapText, tile, (at<int>(tile,8)-width)/2,
               (at<int>(tile,12)-at<short>(font,0x13))/2, letter);
    }
    RefreshTurnPanel(s, nullptr, 0);
}
}
