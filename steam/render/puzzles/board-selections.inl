extern "C" void __fastcall SelectGridLetter(P self, void *, int x, int y)
{
    int fontHeight = (*at<P *>(self, 0x19a))[9];
    x -= at<int>(self, 0x14) + 330;
    y -= at<int>(self, 0x18) + 195 - fontHeight;
    if (x < 0 || y < 0 || x % 15 >= 13) return;
    int col = x / 15, row = y / 36;
    if (row >= 5 || col >= 20) return;
    unsigned char letter = self[0x4df + row * 21 + col];
    if (!letter || letter == ' ') return;
    views::invoke(gameEntry::flashGridLetter, self, 0);
    at<int>(self, 0x5b7) = row;
    at<int>(self, 0x5bb) = col;
    views::invoke(gameEntry::flashGridLetter, self, 1);
}

namespace boardPieces {
static void drawAll(P self, P skip = nullptr)
{
    for (P p = pieces::first(self); p; p = pieces::info(p).next) {
        if (p != skip) views::dispatch(self, 0xe8, p, at<P>(self, 0x105), 0);
    }
}
}

extern "C" void __fastcall PickUpBoardTile(P self, void *, P tile, int x, int y)
{
    using views::invoke;
    using views::dispatch;
    gameUI::unlinkPiece(self, tile);
    gameUI::appendPiece(self, tile);
    dispatch(self, 0xe4, tile);
    boardPieces::drawAll(self, tile);
    invoke(0x431c7b, self, pieces::info(tile).bounds);
    invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
    dispatch(self, 0xe8, tile, at<P>(self, 0x105), 1);
    pieces::held(self) = tile;
    at<int>(self, 0x10d) = x;
    at<int>(self, 0x111) = y;
    invoke(0x432cb3, self, tile);
}

extern "C" void __fastcall SnapGridTarget(P, void *, P drag)
{
    auto snap = [](int value, int origin) {
        return value <= origin ? value : origin + ((value-origin+9)/18)*18;
    };
    auto &piece = pieces::info(drag);
    piece.x = snap(piece.bounds.left, 0);
    piece.y = snap(piece.bounds.top, 17);
    // Only the cell index resets. The next bytes hold orientation,
    // rotation step and draw order, including while dragging the grille.
    piece.index = 0;
}

extern "C" int __fastcall MatchGridTarget(P self, void *)
{
    const auto &grille = pieces::info(pieces::item(self,0));
    int col = (grille.bounds.left - 72) / 18;
    int row = (grille.bounds.top - 89) / 18;
    int &found = at<int>(self, 0x120b);
    const int *target = game<int *>(0x540f48);
    for (int i = 0; i < 10; ++i, target += 3) {
        if (found & (1 << i)) continue;
        if (target[0] == col && target[1] == row && target[2] == grille.orientation) {
            found |= 1 << i;
            views::invoke(0x49cd89, self, i, 1);
            break;
        }
    }
    if (found != 0x3ff) return 0;
    *game<P>(0x5677f7) = 1;
    views::invoke(0x44672e, game<P>(gameSlot::profile), 111, 2);
    views::invoke(0x44672e, game<P>(gameSlot::profile), 114, 1);
    return 1;
}

extern "C" void __fastcall ReleaseLargeSlots(P self, void *)
{
    P slot = self + 0x16a;
    for (int i = 0; i < 36; ++i, slot += 11) {
        if (at<short>(slot, 0) != -1) views::invoke(0x467fbc, self, slot);
    }
    puzzle::dispose(at<P>(self, 8));
    if (P list = at<P>(self, 4)) {
        at<int>(list, 0x94) = at<int>(self, 0);
        puzzle::dispose(list);
    }
    auto release = game<void(__cdecl *)(P)>(gameEntry::freeGameObject);
    release(at<P>(self, 0x1c));
    release(at<P>(self, 0x18));
}

namespace letterGrid {
using views::invoke;
using views::dispatch;
static raster::Region bounds()
{
    auto r = *game<raster::Region *>(0x569640);
    if (r.left > r.right) std::swap(r.left, r.right);
    if (r.top > r.bottom) std::swap(r.top, r.bottom);
    return {r.left+311, r.top+162, r.right+311, r.bottom+162};
}

static void paintLetter(P s,P canvas,P font,int row,int col,int x,int y)
{
    Pixel color{};
    raster::state(canvas).smoothFont = font;
    raster::state(canvas).penX = x;
    raster::state(canvas).penY = y;
    char letter[] = {char(s[0x549+21*row+col]),0};
    dispatch(canvas,0x28,&color,8,8,8);
    invoke(gameEntry::drawText,canvas,letter,0);
    raster::state(canvas).smoothFont = nullptr;
}

extern "C" void __fastcall PaintLetterGrid(P s, void *, int present)
{
    P canvas = at<P>(s, 0x101), font = at<P>(s, 0x19a);
    int first = 195 - (*reinterpret_cast<P *>(font))[9];
    Pixel color{};
    for (int row=0;row<5;++row)
        for (int col=0;col<21;++col)
            paintLetter(s,canvas,font,row,col,330+col*15,first+row*36);
    if (!present) return;
    controlPaint::Paint paint(nullptr);
    P dst = paint.canvas;
    at<Pixel>(dst, 0xd4) = *dispatch<Pixel *>(dst, 0x28, &color, 252, 0, 252);
    auto &flags = at<unsigned short>(dst, 0x5e);
    flags |= 8;
    SelectCanvasRaster(dst, nullptr, (flags >> 4) & 15, -1);
    invoke(gameEntry::copyCanvasRegion, dst, at<int>(s, 0x14)+311, at<int>(s, 0x18)+162, canvas, bounds());
}

extern "C" void __fastcall FlashGridLetter(P s, void *, int mode)
{
    int x = at<int>(s, 0x14) + at<int>(s, 0x5bb)*15 + 330;
    int y = at<int>(s, 0x18) + at<int>(s, 0x5b7)*36 + 192;
    controlPaint::Paint paint(nullptr);
    P canvas = paint.canvas;
    Pixel color{};
    if (!mode || (mode == -1 && !at<int>(s, 0x5bf))) dispatch(canvas, 0x28, &color, 8, 8, 8);
    else dispatch(canvas, 0x28, &color, 255, 255, 0);
    auto &flags = raster::state(canvas).flags;
    flags &= ~8u;
    SelectCanvasRaster(canvas, nullptr, (flags >> 4) & 15, -1);
    raster::state(canvas).filled = 1;
    invoke(gameEntry::drawCanvasRectangle, canvas, x, y, x+11, y+1);
    flags |= 8;
    SelectCanvasRaster(canvas, nullptr, (flags >> 4) & 15, -1);
}

extern "C" void __fastcall OpenLetterGrid(P s, void *)
{
    invoke(gameEntry::startPatternDialog, s);
    at<P>(s, 0x4db) = invoke<P>(gameEntry::extractCanvasRegion, at<P>(s, 0x101), bounds());
    if (!s[0x549]) {
        memset(s+0x549, ' ', 105);
        s[0x5b2] = 0;
    }
    PaintLetterGrid(s, nullptr, 0);
    gameUI::setFocusCapture(puzzle::manager(), s, 1);
    dispatch(s, 0xac);
    gameUI::startTimer(puzzle::manager(), s, 0, {250});
    if (invoke<int>(0x498dfa, s)) *game<BYTE *>(0x5677f7) = 1;
}
}

namespace letterGrid {
extern "C" void __fastcall TypeGridLetter(P s,void *,int key)
{
    int row = at<int>(s,0x5b7), col = at<int>(s,0x5bb);
    auto &result = *game<P>(0x5677f7);
    if (unsigned(row)<5 && unsigned(col)<21 && unsigned(key)<256 && (isalnum(key) || key==' ')) {
        key = toupper(key);
        s[0x549+21*row+col] = static_cast<BYTE>(key);
        P canvas = at<P>(s,0x101), font = at<P>(s,0x19a);
        int height = at<P>(font,0)[9];
        int x = 330+15*col, y = 195+36*row-height;
        auto source = bounds();
        source.left += x-622;
        source.right += x-622;
        source.top += y-324;
        source.bottom += y-324;
        CopyCanvasRegion(canvas,nullptr,x,y,at<P>(s,0x4db),source);
        paintLetter(s,canvas,font,row,col,x,y);
        {
            controlPaint::Paint paint(nullptr);
            raster::Region cell{x,y,x+14,y+height-1};
            CopyCanvasRegion(paint.canvas,nullptr,at<int>(s,0x14)+x,at<int>(s,0x18)+y,canvas,cell);
        }
        if (invoke<int>(0x498dfa,s)) {
            if (result!=3) result = 1;
            gameUI::endDialog(s,0);
        } else if (at<int>(s,0x5d7)) {
            invoke(0x4978c1,s);
            if (!at<int>(s,0x5bb)) invoke(0x4977ac,s);
        }
    }
    invoke(gameEntry::sequenceDialogKey,s,key);
    if (!s[0x5db] && result==3) {
        at<int>(s,0x98) = at<int>(s,0x84) = 0;
        s[0x5db] = 1;
        invoke(0x49774b,s);
        for (int i=0;i<106;++i) s[0x549+i] = static_cast<BYTE>(toupper(s[0x4df+i]));
        PaintLetterGrid(s,nullptr,1);
    }
    if (key==9) dispatch(s,0xac);
}
}
