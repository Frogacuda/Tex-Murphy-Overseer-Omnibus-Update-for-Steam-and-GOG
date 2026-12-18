#include "region-tree.h"
#pragma pack(push, 1)
struct PuzzleProgress {
    char prefix[0x10e];
    int marked, exact;
    void Count();
    void confirm();
};

struct PieceDescription {
    int id;
    char data[16];
};

struct CycleSelection {
    char prefix[0x20];
    int value, index;
    int advance();
};
#pragma pack(pop)


extern "C" {
    extern unsigned char puzzleFlags[];
    extern PieceDescription pieceDescriptions[];
    extern int cycleLength, cycleValues[];
}

void PuzzleProgress::Count()
{
    marked = exact = 0;
    for (int i = 0; i < 25; ++i) {
        if (puzzleFlags[i] & 1) ++marked;
        if (puzzleFlags[i] == 1) ++exact;
    }
}

int Box::Add(int id)
{
    if (count >= 4) return 0;
    for (int slot = 0; slot < 4; ++slot) {
        if (pieces[slot]) continue;
        pieces[slot] = id;
        for (int i = 0; i < 9; ++i) {
            if (pieceDescriptions[i].id == id) {
                indices[slot] = i;
                break;
            }
        }
        ++count;
        return 1;
    }
    return 0;
}

int CycleSelection::advance()
{
    if (++index >= cycleLength) index = 0;
    value = cycleValues[index];
    return index;
}
