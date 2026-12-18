#pragma once

namespace raster {
template<class Pixel>
void copyKeyed(Pixel *&src, Pixel *&dst, unsigned count, unsigned key,
               int step, unsigned fraction, unsigned &position)
{
    for (unsigned i = 0; i < count; ++i) {
        if ((*src & 0x00fcfcfcu) != key) *dst = *src;
        ++dst;
        unsigned previous = position;
        position += fraction;
        src += step + int(position < previous);
    }
}
}
