#pragma once

#pragma pack(push, 1)
struct PuzzlePiece {
    struct Mask {
        using Test = int (__thiscall*)(Mask*, int, int);
        Test* methods;
    };
    int reserved;
    Mask* mask;
    int left, top, right, bottom;
    char gap[9];
    unsigned char state, reserved22, order;
    char reserved24[14];
    PuzzlePiece *next, *previous;

    __forceinline bool contains(int x, int y) const
    {
        if (x < left || x > right || y < top || y > bottom) return false;
        return mask->methods[0x34 / 4](mask, int(unsigned(x) - left), int(unsigned(y) - top)) == 0;
    }
};
#pragma pack(pop)
static_assert(sizeof(PuzzlePiece) == 0x3a);
