namespace boardPieces {
using raster::Region;
using views::invoke;
using views::dispatch;

static void translate(Region &box, int x, int y)
{
    box.left += x;
    box.right += x;
    box.top += y;
    box.bottom += y;
}

static void present(P self, P screen, Region box)
{
    CopyCanvasRegion(screen, nullptr, at<int>(self, 0x14) + box.left,
        at<int>(self, 0x18) + box.top, at<P>(self, 0x105), box);
}

// The virtual painter also updates the board used for hit tests and the
// next background save. Present the old footprint after drawing the new
// one so the overlap contains the current piece.
template<class Change>
static void updateDrag(P self, Change change, bool rotating)
{
    P piece = at<P>(self, 0x544);
    if (!piece) return;
    auto &box = at<Region>(piece, 8);
    Region old = box;
    invoke(0x434dc4, self, old);
    int &x = at<int>(self, 0x10d), &y = at<int>(self, 0x111);
    change(piece, box, x, y);
    invoke(0x431c7b, self, box);
    controlPaint::Paint paint(nullptr);
    dispatch(self, 0xe8, piece, at<P>(self, 0x105), 1);
    present(self, paint.canvas, old);
    if (!rotating) return;
    if (box.right < x || box.bottom < y) {
        x = box.left + (abs(box.right - box.left) + 1) / 2;
        y = box.top + (abs(box.bottom - box.top) + 1) / 2;
        invoke(gameEntry::positionGamePointer, puzzle::cursor(), x, y);
    }
    invoke(0x432cb3, self, piece);
}
}

extern "C" void __fastcall OrientBoardPiece(P self, void *, P piece, int direction, int constrain)
{
    using namespace boardPieces;
    // The image pointers occupy two slots before the frame count.
    int frames = piece[0x2e];
    if (frames < 1 || frames > 2) return;
    direction &= 7;
    int frame = piece[0x2f] = direction % frames;
    P image = at<P>(piece, 4) = at<P>(piece, 0x26 + frame * 4);
    auto &orientation = piece[0x30 + frame];
    piece[0x21] = orientation;

    // Each cached image rotates in quarter turns. Take the shorter arc,
    // preferring clockwise for a half turn.
    int forward = (direction - orientation) & 7;
    int sign = forward > 4 ? -1 : 1;
    int turns = std::min(forward, 8 - forward) / 2;
    if (turns) {
        P scratch = at<P>(self, 0x109);
        int w = at<int>(image, 8), h = at<int>(image, 12);
        if (at<int>(scratch, 8) * at<int>(scratch, 12) < w * h)
            invoke(0x4ab37a, scratch, w, h);
        for (int i = 0; i < turns; ++i) invoke(0x4ab144, image, scratch, sign);
    }
    orientation = (orientation + 2 * turns * sign) & 7;
    piece[0x21] = static_cast<unsigned char>(direction);
    Region &box = at<Region>(piece, 8);
    box.right = box.left + at<int>(image, 8) - 1;
    box.bottom = box.top + at<int>(image, 12) - 1;
    if (!constrain) return;
    translate(box, std::min(0, at<int>(self, 0x10c0) - box.right),
                   std::min(0, at<int>(self, 0x10c4) - box.bottom));
    if (at<P>(self, 0x10c8)) invoke(0x4333ff, self, piece);
}

extern "C" void __fastcall MoveBoardPiece(P self, void *, int x, int y)
{
    boardPieces::updateDrag(self, [=](P, raster::Region &box, int &lastX, int &lastY) {
        boardPieces::translate(box, x - lastX, y - lastY);
        lastX = x;
        lastY = y;
    }, false);
}

extern "C" void __fastcall TurnBoardPiece(P self, void *, int step)
{
    if (!step) return;
    boardPieces::updateDrag(self, [=](P piece, raster::Region &, int &, int &) {
        OrientBoardPiece(self, nullptr, piece, (piece[0x21] + step) & 7, 1);
    }, true);
}

extern "C" void __fastcall RefreshBoardPiece(P self, void *, P piece)
{
    boardPieces::drawAll(self);
    controlPaint::Paint paint(nullptr);
    puzzle::keyArtwork(paint.canvas);
    boardPieces::present(self, paint.canvas, at<raster::Region>(piece, 8));
}

extern "C" void __fastcall PaintPieceBoard(P self, void *)
{
    using namespace boardPieces;
    int height = at<int>(at<P>(puzzle::manager(), 0x1c), 12);
    BlitCanvas(at<P>(self, 0x105), nullptr, 0, 0, at<P>(self, 0x101));
    if (self[0x10cc] && height == 480) invoke(gameEntry::showBoardStatus, self, 1);
    drawAll(self);
    controlPaint::Paint paint(nullptr);
    puzzle::keyArtwork(paint.canvas);
    BlitCanvas(paint.canvas, nullptr, at<int>(self, 0x14), at<int>(self, 0x18), at<P>(self, 0x105));
    dispatch(self, 0xf0);
    if (self[0x10cc] && height >= 600) invoke(gameEntry::showBoardStatus, self, 1);
    if (P overlay = at<P>(self, 0x10c8)) {
        if (!(overlay[0xcc] & 128)) invoke(0x41c1e9, overlay);
        invoke(gameEntry::paintPuzzleReadout, overlay, paint.canvas, 3);
    }
}

extern "C" void __fastcall PickUpLayeredTile(P self, void *, P piece, int x, int y)
{
    using namespace boardPieces;
    if (!at<int>(self, 0x1a13)) return PickUpBoardTile(self, nullptr, piece, x, y);

    invoke(0x435dae, self, piece);
    invoke(0x432d6b, self, piece);
    Region &box = at<Region>(piece, 8);
    constexpr Region field{159, 86, 474, 401};
    P canvas = at<P>(self, 0x105);
    for (auto area : {box, field})
        CopyCanvasRegion(canvas, nullptr, area.left, area.top, at<P>(self, 0x101), area);

    // The field callbacks use the left edge to decide which tiles participate.
    // Exclude the lifted tile until the board below it has been recomputed.
    box.left += 1000;
    invoke(0x4759b4, self);
    dispatch(self, 0xf8);
    box.left -= 1000;
    invoke(0x47501e, self, canvas);
    at<int>(self, 0x1a13) = at<int>(self, 0x1a17);
    auto draw = [canvas](P tile) {
        BlitCanvas(canvas, nullptr, at<int>(tile, 8), at<int>(tile, 12), at<P>(tile, 4));
    };
    for (P p = at<P>(self, 0x10a0); p; p = at<P>(p, 0x32))
        if (p != piece) draw(p);
    invoke(0x431c7b, self, box);
    draw(piece);
    invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
    {
        controlPaint::Paint paint(nullptr);
        present(self, paint.canvas, field);
        present(self, paint.canvas, box);
    }
    at<P>(self, 0x544) = piece;
    at<int>(self, 0x10d) = x;
    at<int>(self, 0x111) = y;
    invoke(0x432cb3, self, piece);
}
