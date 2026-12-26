#pragma once
#include "../gpu.h"

namespace native::corridor {
constexpr unsigned left = 68, right = 69;
constexpr unsigned columns = 132, side = 256;

// The original UVs stop short of the last column. Both panels must meet
// between texels 131 and 132 so a sample at the join sees both images.
inline void mapPanel(unsigned material, float &u, float &v)
{
    constexpr float edge = 0.51166755f;
    if (std::abs(u-edge) < 0.00001f) {
        u = edge;
        if (material == left) v *= 0.99599415f / 0.98839259f;
    }
    u = 0.5f * ((material == right ? 1.f : 0.f) + u / edge);
}

// Discard the repeated padding. Decode each half with its own palette
// before generating mips so lower levels share the same continuous image.
inline void upload(Gpu &gpu, const std::array<Image,256> &images)
{
    auto &pixels = gpu.texturePixels;
    pixels.resize(2 * columns * side);
    for (unsigned slot : {left, right}) {
        const auto &im = images[slot];
        require(im.w == side && im.h == side && im.indices.size() == side*side, "corridor panel");
        for (unsigned y = 0; y < side; ++y) {
            auto dst = pixels.data() + (2*y + (slot == right))*columns;
            for (unsigned x = 0; x < columns; ++x)
                dst[x] = im.palette[im.indices[y*side+x]] | 0xff000000u;
        }
    }
    gpu.uploadPixels(Gpu::panorama, 2*columns, side, pixels.data(), false);
}
}
