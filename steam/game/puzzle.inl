#pragma pack(push, 1)
struct WorldClock {
    char reserved[0x111];
    unsigned char readout[0x53c - 0x111];
    int index, hour, east, west;
    void Sync();
};

void WorldClock::Sync()
{
    const auto* digits = readout + 2 * index;
    hour = (digits[0] - '0') * 10 + (digits[1] - '0');
    east = (hour + 9) % 24;
    west = (hour + 18) % 24;
}

struct CharacterGrid {
    char reserved[0x4df];
    char grid[5][21], answer[5][21];
    char padding[2];
    int lastRow, row, column;
    int reservedField, lengths[5];
    void move(int horizontal, int vertical);
    void MoveLeft();
    void MoveRight();
    void MoveUp();
    void MoveDown();
};

// The second 105 bytes hold the player's answer. Search only the
// original five rows and stop after one revolution if a line is blank.
void CharacterGrid::move(int horizontal, int vertical)
{
    if (unsigned(lastRow) >= 5 || unsigned(row) > unsigned(lastRow) || unsigned(column) >= 21) return;
    const int limit = horizontal ? lengths[row] : lastRow + 1;
    if (limit <= 0 || limit > 21) return;
    int x = column, y = row;
    for (int i = 0; i < limit; ++i) {
        if (horizontal) x = (x + limit + horizontal) % limit;
        else y = (y + limit + vertical) % limit;
        if (x < lengths[y] && grid[y][x] && grid[y][x] != ' ') {
            row = y;
            column = x;
            return;
        }
    }
}

void CharacterGrid::MoveLeft()  { move(-1, 0); }
void CharacterGrid::MoveRight() { move(1, 0); }
void CharacterGrid::MoveUp()    { move(0, -1); }
void CharacterGrid::MoveDown()  { move(0, 1); }
#pragma pack(pop)

struct FlagRecord {
    char reserved[8];
    unsigned flags;
    int hasBit1();
    int hasBit2();
    void selectBit1();
};

int FlagRecord::hasBit1() { return (flags & 2) != 0; }
int FlagRecord::hasBit2() { return (flags & 4) != 0; }
void FlagRecord::selectBit1() { if (flags & 1) flags = 2; }

#pragma pack(push, 1)
struct TextEntry {
    char reserved[0x123f], text[0x125d - 0x123f];
    int cursor;
    char padding[0x128c - 0x125d - 4];
    int length;
    void clear();
};

void TextEntry::clear()
{
    for (int i = 0; i < 15; ++i) text[i] = ' ';
    text[length] = 0;
    cursor = 0;
}

struct AdjustList {
    char reserved[0x10d];
    short value;
    char gap[0x2001 - 0x10d - 2];
    unsigned char changed;
    void Process(int id, short* pairs);
};

// A negative-one key terminates the list. Only the first match applies.
void AdjustList::Process(int id, short* pairs)
{
    for (; pairs[0] != -1; pairs += 2) {
        if (pairs[0] == id) {
            value = static_cast<short>(value + pairs[1]);
            changed = 1;
            break;
        }
    }
}
#pragma pack(pop)
