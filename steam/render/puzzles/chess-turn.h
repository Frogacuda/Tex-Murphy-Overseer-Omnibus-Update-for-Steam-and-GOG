#pragma once

namespace chess {
// CHESS2.MOV stores one little-endian offset per enabled move. The
// on-screen order differs from the bit order in the move mask.
struct Turn {
    int mask;
    int targets[8]{};

    explicit Turn(const unsigned char *stream)
    {
        auto word = [&] {
            const int value = stream[0] | (stream[1] << 8);
            stream += 2;
            return value;
        };
        mask = word();
        for (int id = 0; id < 8; ++id)
            if (active(id)) targets[id] = word();
    }

    static int move(int row)
    {
        constexpr int order[] = {5,1,6,2,3,0,7,4};
        return order[row];
    }
    bool active(int id) const { return (mask & (1 << id)) != 0; }
    int label(int id) const { return id == 4 && (mask & 0x100) ? 8 : id; }
};
}
