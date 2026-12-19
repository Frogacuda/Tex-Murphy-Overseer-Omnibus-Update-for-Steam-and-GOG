namespace chessMoves
{
using raster::Region;
using views::dispatch;
using views::invoke;
static void delay(int ms, int mode)
{
    game<void(__cdecl *)(int, int)>(gameEntry::waitPuzzleInput)(ms, mode);
}

extern "C" P __fastcall InitChessBoard(P s, void *)
{
    puzzle::initBoard(s, 12, 0x52a3d0);
    for (int off : {0x133b, 0x1343, 0x135f, 0x157f})
        at<P>(s, off) = nullptr;
    at<Region>(s, 0x1347) = at<Region>(s, 0x1363) = {};
    s[0x1583] = 1;
    P file = invoke<P>(gameEntry::openGameArchive, gameAbi::slot(gameSlot::packReader), game<P>(0x539470), 0);
    if (!file)
        return s;
    at<P>(s, 0x1337) = s + 0x120b;
    invoke(gameEntry::readArchiveMember, gameAbi::slot(gameSlot::packReader), file, game<P>(0x53947c), s + 0x1337);
    ++at<P>(s, 0x1337);
    invoke(gameEntry::closeStream, gameAbi::slot(gameSlot::packReader), file);
    auto load = game<P(__cdecl *)(P, P)>(gameEntry::loadPanelArt);
    at<P>(s, 0x1343) = load(game<P>(0x539498), game<P>(0x539488));
    at<P>(s, 0x135f) = load(game<P>(0x5394b4), game<P>(0x5394a4));
    at<P>(s, 0x133b) = invoke<P>(gameEntry::readSmoothFont, gameAbi::slot(gameSlot::resources), game<P>(0x5394cc), game<P>(0x5394c0));
    for (int offset : {0x1343, 0x135f})
    {
        P image = at<P>(s, offset);
        if (!image)
        {
            s[0x120a] = 1;
            return s;
        }
        at<Region>(s, offset + 4) = {0, 0, at<int>(image, 0x8) - 1, at<int>(image, 0xc) / 3 - 1};
        memset(s + offset + 20, 1, 8);
    }
    at<P>(s, 0x13eb) = at<P>(s, 0x13f7) = nullptr;
    at<int>(s, 0x13e7) = -1;
    memset(s + 0x137f, 0, 104);
    at<int>(s, 0x133f) = 0;
    puzzleRules::LoadTurnLabels(s, nullptr);
    return s;
}

extern "C" void __fastcall DrawTurnMessage(P s, void *, int message, int reply)
{
    Region box{30, 410, 359, 459};
    P canvas = at<P>(s, 0x101);
    actionIcons::rgb(canvas, 24, 24, 24);
    at<int>(canvas, 0x58) = 1;
    DrawCanvasRectangle(canvas, nullptr, 30, 410, 359, 459);
    P label = message == 1 ? at<P>(s, 0x152f) : message == 2 ? at<P>(s, 0x1533) : nullptr;
    if (label)
    {
        P font = at<P>(canvas, 0x68) = at<P>(s, 0x133b);
        int x = 30 + (330 - invoke<int>(gameEntry::smoothTextWidth, font, label)) / 2;
        int y = 410 + (50 - at<P>(font, 0x0)[9]) / 2;
        controlPaint::position(canvas, x, y);
        actionIcons::rgb(canvas, reply ? 0 : 255, reply ? 104 : 255, reply ? 255 : 0);
        invoke(gameEntry::drawText, canvas, label, 0);
    }
    controlPaint::Paint paint(nullptr);
    CopyCanvasRegion(paint.canvas, nullptr, at<int>(s, 0x14) + 30, at<int>(s, 0x18) + 410, canvas, box);
}

extern "C" void __fastcall PlayChessMove(P s, void *, int side, int reply, int index)
{
    int move = at<int>(s, 0x137f + 13 * index);
    P entry = game<P>(reply ? 0x539370 : 0x5393b0) + 8 * move;
    int base = side == 1 ? 23 : 0;
    P piece = s + 0x548 + 58 * (base + at<int>(entry, 0x0));
    P target = s + 0x13c + 4 * (at<int>(entry, 0x4) + (side == 1 ? 64 : 0));
    int x = at<short>(target, 0x0), y = at<short>(target, 0x2);
    controlPaint::Paint paint(nullptr);
    auto &box = at<Region>(piece, 0x8);
    at<int>(s, 0x13f3) = at<int>(s, 0x18) + box.top;
    at<int>(s, 0x13ef) = at<int>(s, 0x14) + box.left;
    at<P>(s, 0x13eb) = piece;
    dispatch(s, 0xf4, piece, at<int>(s, 0x13ef), at<int>(s, 0x13f3));
    int dx = x - box.left - (abs(box.right - box.left) + 1) / 2, dy = y - box.bottom;
    int steps = std::max(abs(dx), abs(dy)) / 3;
    // Accumulate fractional pixels and land exactly on the square.
    int px = (at<int>(s, 0x14) + box.left) * 256, py = (at<int>(s, 0x18) + box.top) * 256;
    for (int n = 0; n < steps; ++n)
    {
        px += dx * 256 / steps;
        py += dy * 256 / steps;
        dispatch(s, 0x5c, px >> 8, py >> 8);
        delay(20, 0);
    }
    invoke(0x431810, s, at<int>(s, 0x14) + x - (abs(box.right - box.left) + 1) / 2,
           at<int>(s, 0x18) + y - abs(box.bottom - box.top));
    at<P>(s, 0x13f7) = nullptr;
    int col, row;
    invoke(0x4356b8, s, piece, &col, &row);
    for (int j = base; j < base + 23; ++j)
    {
        P other = s + 0x548 + 58 * j;
        if (other == piece)
            continue;
        int a, b;
        invoke(0x4356b8, s, other, &a, &b);
        if (a != col || b != row)
            continue;
        at<P>(s, 0x13f7) = other;
        at<int>(s, 0x13fb) = at<int>(s, 0x14) + at<int>(other, 0x8);
        at<int>(s, 0x13ff) = at<int>(s, 0x18) + at<int>(other, 0xc);
        dispatch(s, 0xe4, other);
        boardPieces::translate(at<Region>(other, 0x8), 1000, 0);
        break;
    }
    invoke(0x43579c, s, 1);
    RefreshBoardPiece(s, nullptr, piece);
}

extern "C" void __fastcall PickChessMove(P s, void *, int x, int y)
{
    int u = x - at<int>(s, 0x14), v = y - at<int>(s, 0x18);
    invoke(gameEntry::setFocusCapture, puzzle::manager(), 0, 0);
    P child = invoke<P>(gameEntry::findWindowAtPoint, puzzle::manager(), s, x, y);
    if (child && child != s)
        dispatch(child, 0x38, x, y);
    if (!at<int>(s, 0x133f) && v >= 270 && (v - 270) % 20 != 19)
    {
        int row = (v - 270) / 20;
        if (row < 8 && s[0x138b + 13 * row] == 1)
        {
            if (selectorEvents::contains(*game<Region *>(0x563928), u, v))
                invoke(0x40b8c2, s, row);
            else if (selectorEvents::contains(*game<Region *>(0x563918), u, v))
                invoke(0x40b961, s, row);
        }
    }
    invoke(gameEntry::setFocusCapture, puzzle::manager(), s, 1);
    dispatch(s, 0xac);
}

extern "C" void __fastcall CommitChessTurn(P s, void *, int row)
{
    P entry = s + 0x137f + 13 * row;
    s[0x1373 + row] = 2;
    invoke(0x40a9c7, s, row, 1);
    if (at<int>(s, 0x13e7) != row)
    {
        invoke(0x40bc52, s);
        PlayChessMove(s, nullptr, 0, 0, row);
    }
    else if (row >= 0)
    {
        s[0x1357 + row] = 1;
        invoke(0x40a5c0, s, row, 1);
    }
    {
        controlPaint::Paint paint(nullptr);
        PlayChessMove(s, nullptr, 1, 0, row);
        invoke(0x40be1a, s, at<int>(entry, 0x0));
        s[0x1373 + row] = 1;
        invoke(0x40a9c7, s, row, 1);
    }
    auto clear = [&] {
        at<int>(s, 0x13e7) = -1;
        at<P>(s, 0x13eb) = at<P>(s, 0x13f7) = nullptr;
    };
    clear();
    entry[12] = 2;
    P &stream = at<P>(s, 0x1337);
    stream = s + 0x120b + at<int>(entry, 0x8);
    int message = *stream++;
    DrawTurnMessage(s, nullptr, message, 0);
    if (message == 2)
    {
        *game<P>(0x5677f7) = 1;
        at<int>(s, 0x133f) = 1;
        invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
        invoke(gameEntry::playPuzzleNarration, s, 96, 12, 1);
        invoke(gameEntry::showGamePointer, puzzle::cursor());
        invoke(gameEntry::endDialog, s, 0);
        return;
    }
    delay(1000, 1);
    at<int>(s, 0x137f) = *stream++;
    at<int>(s, 0x1387) = 0;
    for (int side : {0, 1})
        PlayChessMove(s, nullptr, side, 1, 0);
    clear();
    message = *stream++;
    DrawTurnMessage(s, nullptr, message, 1);
    if (message != 2)
        return invoke(0x40a074, s, 1);
    *game<P>(0x5677f7) = 0;
    at<int>(s, 0x133f) = 1;
    {
        controlPaint::Paint paint(nullptr);
        delay(5000, 2);
    }
    invoke(gameEntry::endDialog, s, 0);
}
} // namespace chessMoves
