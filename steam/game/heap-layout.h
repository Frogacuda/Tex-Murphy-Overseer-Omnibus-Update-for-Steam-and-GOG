#pragma once
struct GameSegment {
    struct Block {
        unsigned marker, reserved, used, bytes, distanceToPrevious;
        unsigned char *data() { return reinterpret_cast<unsigned char *>(this + 1); }
        Block *next() { return reinterpret_cast<Block *>(data() + bytes); }
    };
    Block *base;
    unsigned char *end;
    Block *available;
    unsigned bytes, reserved, occupied, allocations, padding[3], flags;
};
static_assert(sizeof(GameSegment) == 44 && sizeof(GameSegment::Block) == 20);
