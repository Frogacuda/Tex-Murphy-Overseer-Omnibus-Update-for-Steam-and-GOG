#pragma once

#include "board-piece.h"
#pragma pack(push, 1)
struct PuzzlePiece : BoardPieceData<Rect,PuzzlePiece> {
    struct Mask {
        using Test = int (__thiscall*)(Mask*, int, int);
        Test* methods;
    };
    __forceinline bool contains(int x, int y) const
    {
        if (x < bounds.left || x > bounds.right || y < bounds.top || y > bounds.bottom) return false;
        auto *mask = reinterpret_cast<Mask *>(image);
        return mask->methods[0x34 / 4](mask, int(unsigned(x) - bounds.left), int(unsigned(y) - bounds.top)) == 0;
    }
};
#pragma pack(pop)
static_assert(sizeof(PuzzlePiece) == 0x3a);
