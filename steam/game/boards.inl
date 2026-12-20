#pragma pack(push, 1)
struct Block {
    char reserved[8];
    Rect box;
};

struct BlockBoard {
    char reserved[0x120b];
    signed char cells[5][8];
    int Wide(Block*, int row, int column);
    int supported(Block*, int row, int column);
};

int BlockBoard::supported(Block* piece, int row, int column)
{
    int height = span(piece->box.top, piece->box.bottom) / 60;
    if (unsigned(row) >= 5 || unsigned(column) >= 8 || height < 1 || height > 5 - row)
        return 0;
    return row + height == 5 || cells[row + height][column] != -1;
}

// A wide piece can balance in the middle, rest on both sides, or be
// wedged between neighbors. The original treats either half of an even
// width as center support. Columns outside the board act as solid walls.
int BlockBoard::Wide(Block* piece, int row, int column)
{
    int width = span(piece->box.left, piece->box.right) / 60;
    if (unsigned(row) >= 5 || unsigned(column) >= 8 || width < 1 || width > 8 - column)
        return 0;
    // DropDomino can check the bottom row directly. The bytes after the
    // board are occupancy masks and must never determine floor support.
    if (row == 4) return 1;
    auto below = &cells[row + 1][column];
    bool left = false, right = false;
    for (int i = 0; i < width; ++i) {
        if (below[i] == -1) continue;
        if (!(width & 1) || i == width / 2) return 1;
        if (i < width / 2) left = true;
        else right = true;
    }
    if (!left && !right) return 0;
    if (left && right) return 1;
    if ((column == 0 || cells[row][column - 1] != -1) &&
        (column + width >= 8 || cells[row][column + width] != -1)) return 1;

    // With support on one side only, check for a block directly above
    // that contact or one cell closer to the middle.
    int inward = left ? 1 : -1;
    for (int i = 0; i < width; ++i) {
        if (below[i] < 0) continue;
        int x = column + i;
        if (!row || cells[row - 1][x] >= 0 || cells[row - 1][x + inward] >= 0)
            return 1;
    }
    return 0;
}

struct Slider {
    int state, x, unused, type;
    char reserved[36];
    Rect bounds;
    char gap[25];
    int direction;
    char tail[8];
    Slider* next;
};

struct TrackBoard {
    char reserved[0x7a5];
    Slider* first;
    int CanSlide(Slider* piece);
};

int TrackBoard::CanSlide(Slider* piece)
{
    if (piece->direction == -1 && piece->x == 0) return 0;
    if (!piece->state && piece->direction == 1 && piece->x == 540) return 0;
    int probe = piece->direction == 1
        ? piece->x + span(piece->bounds.left, piece->bounds.right) + 15
        : piece->x - 15;
    for (auto other = first; other; other = other->next) {
        if (other == piece || other->type == 2 || other->type == 3) continue;
        if (other->x <= probe && other->x + span(other->bounds.left, other->bounds.right) > probe)
            return 0;
    }
    return 1;
}
#pragma pack(pop)

#pragma pack(push, 1)
struct MarkerBoard : AreaLayout {
    char reserved[0x115];
    int tolerance, count;
    char gap[0x548 - 0x11d];
    AnchoredArea markers[3];
    int State();
};
#pragma pack(pop)

// The three selectors encode one byte. Each must be within the snap
// tolerance of its own anchor before its index contributes to the result.
int MarkerBoard::State()
{
    if (count != 3) return 0;
    for (auto& marker : markers) {
        int x, y;
        anchor(&marker, &x, &y);
        int dx = marker.x - x, dy = marker.y - y;
        if ((dx < 0 ? -dx : dx) > tolerance || (dy < 0 ? -dy : dy) > tolerance)
            return 0;
    }
    if (markers[0].index == 0 || markers[1].index == 3) return 0;
    unsigned value = markers[2].index - 6;
    if (markers[0].index == 2) value |= 16;
    value |= (unsigned(markers[1].index) - 3) << 6;
    return static_cast<unsigned char>(value);
}
