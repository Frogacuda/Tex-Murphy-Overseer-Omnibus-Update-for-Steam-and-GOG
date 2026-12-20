#pragma once

namespace native {
enum TextureRepeat : unsigned { repeatU = 1, repeatV = 2 };

inline unsigned repeatAxes(float u, float v) noexcept {
    // Allow small interpolation errors at the edges of a single tile.
    return (u < -0.0001f || u > 1.0001f ? repeatU : 0u) |
           (v < -0.0001f || v > 1.0001f ? repeatV : 0u);
}
}
