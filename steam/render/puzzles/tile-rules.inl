namespace tileRules
{
using raster::Region;
using views::dispatch;
using views::invoke;
static bool onBoard(P s, P piece)
{
    return memchr(s + 0x120b, pieces::info(piece).id, 40) != nullptr;
}

extern "C" int __fastcall ScanDominoBoard(P s, void *, int mode)
{
    invoke(0x41714e, s, mode);
    bool valid = true;
    if (s[0x120c] == 255 && s[0x120d] == 255 && s[0x120e] == 255)
    {
        Region gap{165, 46, 346, 109};
        invoke(gameEntry::highlightDomino, s, nullptr, &gap);
        valid = false;
    }
    else
    {
        unsigned seen = 0;
        for (int n = 0; n < 32; ++n)
        {
            int id = at<signed char>(s, 0x120b + n);
            if (id < 0 || id == 99 || (seen & (1u << (id & 31))))
                continue;
            P piece = pieces::item(s,id);
            bool across = abs(pieces::info(piece).bounds.right - pieces::info(piece).bounds.left) >= 60;
            if (!invoke<int>(across ? 0x416cec : 0x417028, s, piece, n / 8, n % 8))
            {
                invoke(gameEntry::highlightDomino, s, piece, 0);
                valid = false;
                break;
            }
            seen |= 1u << (id & 31);
        }
    }
    invoke(0x41714e, s, 0);
    return valid;
}

extern "C" void __fastcall CheckDominoShape(P s, void *)
{
    P misplaced = nullptr;
    for (int row = 0; row < 5; ++row)
        for (int col = 0; col < 8; ++col)
        {
            int x = 140 + 60 * col, y = 140 + 60 * row;
            P tile = invoke<P>(0x431a7b, s, x, y);
            if (!(game<P>(0x53aa58)[row] & (1 << col)))
            {
                if (tile)
                    return;
                continue;
            }
            if (game<P>(0x53aa50)[row] & (1 << col))
                continue;
            if (!tile)
                return;
            if (misplaced || onBoard(s, tile))
                continue;
            P under;
            do
            {
                under = invoke<P>(0x431b7b, s, x, y);
            } while (under && !onBoard(s, under));
            if (!under)
                misplaced = tile;
        }
    if (misplaced)
    {
        s[0x1238] = 252;
        s[0x1239] = 148;
        s[0x123a] = 0;
        s[0x11fd] |= 2;
        invoke(gameEntry::highlightDomino, s, misplaced, 0);
        s[0x1238] = s[0x1239] = 0;
        s[0x123a] = 255;
    }
}

extern "C" P __fastcall InitWordBoard(P s, void *)
{
    puzzle::initBoard(s, 7, 0x52aa78);
    P font = at<P>(s, 0x1270) = invoke<P>(gameEntry::readSmoothFont, gameAbi::slot(gameSlot::resources), game<P>(0x53ab08), game<P>(0x53aafc));
    at<int>(s, 0x1280) = at<int>(s, 0x1284) = 2;
    at<P>(s, 0x1274) = nullptr;
    at<int>(s, 0x1288) = 40;
    at<int>(s, 0x128c) = 9;
    invoke(0x418716, s);
    memcpy(s + 0x124e, s + 0x123f, 15);
    memset(s + 0x120b, 0, 48);
    at<int>(s, 0x123b) = -1;
    P memory = helpEvents::allocate(0xb6);
    if (!memory)
    {
        s[0x120a] = 1;
        return s;
    }
    P badge = at<P>(s, 0x1278) = invoke<P>(0x47fa10, memory, s, 5000);
    at<int>(s, 0x10bc) = at<short>(at<P>(badge, 0x8c), 0x13);
    for (P canvas : {at<P>(s, 0x101), at<P>(s, 0x105)})
        puzzleArtwork::DrawWordBlanks(s, nullptr, canvas);
    char title[51]{};
    gameUI::getString(gameAbi::slot(gameSlot::resources), 60, title, 50);
    int x = 23 + (398 - invoke<int>(gameEntry::smoothTextWidth, font, title)) / 2;
    for (P canvas : {at<P>(s, 0x101), at<P>(s, 0x105)})
    {
        raster::state(canvas).smoothFont = font;
        actionIcons::rgb(canvas, 24, 82, 82);
        controlPaint::position(canvas, x, 169);
        invoke(gameEntry::drawText, canvas, title, 0);
    }
    return s;
}

extern "C" void __fastcall PaintChangedLetters(P s, void *)
{
    controlPaint::Paint paint(nullptr);
    P screen = paint.canvas, field = at<P>(s, 0x127c);
    Pixel previous = at<Pixel>(screen, 0xd4);
    at<Pixel>(screen, 0xd4) = actionIcons::rgb(screen, 0, 0, 0);
    controlPaint::enableTransparency(screen);
    at<P>(screen, 0x68) = at<P>(s, 0x1270);
    int x = at<int>(s, 0x1280);
    for (int j = 0; j < at<int>(s, 0x128c); ++j, x += at<int>(s, 0x1288))
    {
        if (s[0x124e + j] == s[0x123f + j])
            continue;
        CopyCanvasRegion(screen, nullptr, at<int>(field, 0x14) + x, at<int>(field, 0x18), at<P>(s, 0x1274),
                         {x, 0, x + 20, 30});
        char letter[]{static_cast<char>(s[0x123f + j]), 0};
        if (letter[0] == ' ')
            continue;
        actionIcons::rgb(screen, 255, 255, 255);
        controlPaint::position(screen, at<int>(field, 0x14) + x, at<int>(field, 0x18) + at<int>(s, 0x1284));
        invoke(gameEntry::drawText, screen, letter, 0);
    }
    memcpy(s + 0x124e, s + 0x123f, 15);
    at<Pixel>(screen, 0xd4) = previous;
}

extern "C" void __fastcall StartWordBoard(P s, void *)
{
    P field = at<P>(s, 0x127c) = gameUI::dialogItem(s, 2702);
    gameUI::setOwnerDraw(field);
    at<P>(s, 0x1274) = invoke<P>(gameEntry::extractCanvasRegion, at<P>(s, 0x101), at<Region>(field, 0x14));
    invoke(gameEntry::initializeBoardPieces, s);
    invoke(0x43579c, s, 1);
    P file = invoke<P>(gameEntry::openGameArchive, gameAbi::slot(gameSlot::packReader), game<P>(0x53ab14), 0);
    for (int n = 0; n < 8; ++n)
    {
        char name[20]{};
        sprintf_s(name, "atm%02d.gif", 8 + n);
        alignas(4) unsigned char art[48]{};
        invoke(gameEntry::initArchivePicture, art, game<P>(0x53ab2c), name, 0);
        at<P>(s, 0x120b + n * 4) = invoke<P>(gameEntry::tgaCanvas, art, 2, raster::state(itemResources::screen()).bits);
        invoke(gameEntry::destroyTga, art);
    }
    invoke(gameEntry::closeStream, gameAbi::slot(gameSlot::packReader), file);
    invoke(gameEntry::updateAtmButtons, s, 0);
    memcpy(s + 0x1233, s + 0x122b, 8);
    if (!(s[0x11fd] & 1))
    {
        invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
        dispatch(s, 0xa4);
        invoke(gameEntry::playPuzzleNarration, s, 96, 17, 1);
        s[0x11fd] |= 1;
        invoke(gameEntry::showGamePointer, puzzle::cursor());
    }
    invoke(0x4801cf, at<P>(s, 0x1278));
}

extern "C" void __fastcall RemoveWordTile(P s, void *, P tile)
{
    Region &box = pieces::info(tile).bounds;
    P board = at<P>(s, 0x105);
    CopyCanvasRegion(board, nullptr, box.left, box.top, at<P>(s, 0x101), box);
    for (P other = pieces::first(s); other; other = pieces::info(other).next)
        if (other != tile)
            BlitCanvas(board, nullptr, at<int>(other, 0x8), at<int>(other, 0xc), at<P>(other, 0x4));
    invoke(0x431c7b, s, box);
    Region source{0, 0, abs(box.right - box.left), abs(box.bottom - box.top)};
    do
    {
        source.top += 3;
        invoke(0x434dc4, s, box);
        if (source.top <= source.bottom)
            CopyCanvasRegion(board, nullptr, box.left, box.top, pieces::info(tile).frames[0], source);
        {
            controlPaint::Paint paint(nullptr);
            boardPieces::present(s, paint.canvas, box);
        }
        game<void(__cdecl *)(int, int)>(gameEntry::waitPuzzleInput)(40, 0);
    } while (source.top <= source.bottom);
    boardPieces::translate(box, 1000, 1000);
    int id = at<int>(s, 0x123b) = pieces::info(tile).id;
    game<void(__cdecl *)(int)>(0x40e71f)(654 + 2 * id);
    s[0x122b + id] = 2;
    invoke(gameEntry::updateAtmButtons, s, 1);
    invoke(0x418716, s);
    PaintChangedLetters(s, nullptr);
    char *answer = reinterpret_cast<char *>(s + 0x1261);
    gameUI::getString(gameAbi::slot(gameSlot::resources), 500 + id, answer, 15);
    game<char *(__cdecl *)(char *)>(0x5275e0)(answer);
    int length = at<int>(s, 0x128c);
    for (int n = int(strlen(answer)); n < length; ++n)
        answer[n] = ' ';
    answer[length] = 0;
}

extern "C" void __fastcall PressWordBoard(P s, void *, int x, int y)
{
    int id = at<int>(s, 0x123b);
    if (id >= 0)
    {
        P hit = invoke<P>(0x431a7b, s, x - at<int>(s, 0x14), y - at<int>(s, 0x18));
        P tile = pieces::item(s,id);
        OrientBoardPiece(s, nullptr, tile, 0, 1);
        Region &box = pieces::info(tile).bounds;
        int *home = game<int *>(0x53aa78) + id * 2;
        boardPieces::translate(box, home[0] - box.left, home[1] - box.top);
        s[0x122b + id] = 0;
        invoke(gameEntry::updateAtmButtons, s, 1);
        invoke(0x418716, s);
        PaintChangedLetters(s, nullptr);
        at<int>(s, 0x123b) = -1;
        if (hit)
        {
            gameUI::unlinkPiece(s, hit);
            gameUI::appendPiece(s, hit);
        }
        BlitCanvas(at<P>(s, 0x105), nullptr, box.left, box.top, pieces::info(tile).image);
        controlPaint::Paint paint(nullptr);
        puzzle::keyArtwork(paint.canvas);
        BlitCanvas(paint.canvas, nullptr, at<int>(s, 0x14) + box.left, at<int>(s, 0x18) + box.top,
                   pieces::info(tile).image);
    }
    puzzleRules::PressPieceBoard(s, nullptr, x, y);
}

extern "C" void __fastcall DropMagnet(P s, void *, int x, int y)
{
    puzzleRules::SnapMagneticPiece(s, nullptr);
    *game<int *>(0x53aaf8) = 0;
    dispatch(s, 0x104);
    *game<int *>(0x53aaf8) = 1;
    P tile = pieces::held(s);
    if (tile && (pieces::info(tile).x != pieces::info(tile).bounds.left || pieces::info(tile).y != pieces::info(tile).bounds.top))
    {
        const auto &box = pieces::info(tile).bounds;
        int top = std::max(240, box.top), right = box.right;
        if (top < 300 && right > 455)
        {
            if (right > 542)
                top = 310;
            else
                right = 442;
        }
        if (top != box.top || right != box.right)
        {
            dispatch(s, 0x5c, at<int>(s, 0x10d) + right - box.right,
                     at<int>(s, 0x111) + top - box.top);
            x = at<int>(s, 0x14) + right;
            y = at<int>(s, 0x18) + top;
        }
    }
    invoke(0x433b55, s, x, y);
}
} // namespace tileRules
