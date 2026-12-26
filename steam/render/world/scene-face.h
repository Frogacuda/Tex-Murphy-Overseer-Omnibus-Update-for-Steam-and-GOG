#pragma once

namespace regions {
// The final word is reserved (zero) in the shipped room files. Keep
// presentation flags separate from the object ID and moving-mesh bit.
struct SceneFace {
    short count;
    unsigned short first;
    short plane, material;
    unsigned short object;
    enum Mode : unsigned short { normal, twoSided, drawOnly, panorama } mode;
};
static_assert(sizeof(SceneFace) == 12);
}
