#pragma once
#include <cstdint>
namespace native {
constexpr std::uint32_t paletteMask = 0xfcfcfcu;
constexpr std::uint32_t keyMask(bool indexed, std::uint32_t key) {
    return indexed || !(key & 0xff030303u) ? paletteMask : ~0u;
}
// MAP and sprite palettes can expand the same six-bit key to either
// FC00FC or FF00FF. Compare at source precision, ignoring XRGB padding.
inline bool matchesPaletteKey(std::uint32_t pixel, std::uint32_t key)
{
    return ((pixel ^ key) & paletteMask) == 0;
}
}
