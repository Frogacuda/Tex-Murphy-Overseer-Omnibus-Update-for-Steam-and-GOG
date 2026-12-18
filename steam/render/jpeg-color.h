#pragma once

namespace jpeg_color
{
// Each chroma term was truncated separately before adding luma.
// Fixed-point coefficients preserve that rounding for all 256 values.
struct Tables
{
    int blue[256], greenCb[256], greenCr[256], red[256];
    constexpr Tables() : blue{}, greenCb{}, greenCr{}, red{}
    {
        for (int i=0; i<256; ++i)
        {
            int value = i-128;
            red[i] = value * 1402 / 1000;
            blue[i] = value * 1772 / 1000;
            greenCr[i] = value * -71414 / 100000;
            greenCb[i] = value * -34414 / 100000;
        }
    }
};
inline constexpr Tables terms;

inline unsigned char clamp(int value)
{
    return static_cast<unsigned char>(value < 0 ? 0 : value > 255 ? 255 : value);
}

inline void convert(unsigned char *pixel, unsigned width, unsigned height, unsigned stride)
{
    if (!pixel || stride < 3) return;
    for (unsigned y=0; y<height; ++y)
        for (unsigned x=0; x<width; ++x, pixel+=stride)
        {
            int luma = pixel[0], cb = pixel[1], cr = pixel[2];
            pixel[0] = clamp(luma + terms.blue[cb]);
            pixel[1] = clamp(luma + terms.greenCb[cb] + terms.greenCr[cr]);
            pixel[2] = clamp(luma + terms.red[cr]);
        }
}
}
