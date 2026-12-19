#pragma once

namespace raster {
// A row can span several clipped calls. Preserve the fractional sample
// position for the next call, including when the last pixel was keyed.
template<class Pixel, class Fetch>
void blitRow(Pixel *&dst, unsigned count, unsigned key, unsigned mask,
             int step, unsigned fraction, unsigned &phase, Fetch fetch, unsigned &offset)
{
    for (unsigned i = 0; i < count; ++i) {
        Pixel color = fetch(offset);
        if (!mask || ((color ^ key) & mask)) *dst = color;
        ++dst;
        unsigned previous = phase;
        phase += fraction;
        offset += unsigned(step) + (phase < previous);
    }
}
}
