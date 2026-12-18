// Glyph colors arrive already weighted. The lookup table applies the
// complementary coverage to the destination, with eight coverage levels.
static __forceinline const unsigned char* backgroundScale(unsigned char coverage)
{
    return static_cast<const unsigned char*>(fontIntensity.tables[static_cast<unsigned char>(8 - coverage)]);
}

extern "C" void BlendRGB565(unsigned ink, unsigned char coverage, unsigned short* pixel)
{
    auto* scale = backgroundScale(coverage);
    unsigned value = *pixel;
    unsigned r = ((ink >> 11) + scale[value >> 11]) & 31;
    unsigned g = ((ink >> 5) + scale[(value >> 5) & 63]) & 63;
    unsigned b = (ink + scale[value & 31]) & 31;
    *pixel = static_cast<unsigned short>((r << 11) | (g << 5) | b);
}

static __forceinline void blendTriplet(unsigned ink, unsigned char coverage, unsigned char* pixel)
{
    auto* scale = backgroundScale(coverage);
    for (int i = 0; i < 3; ++i)
        pixel[i] = static_cast<unsigned char>((ink >> (8 * i)) + scale[pixel[i]]);
}

extern "C" void BlendBGR24(unsigned ink, unsigned char coverage, unsigned char* pixel)
{
    blendTriplet(ink, coverage, pixel);
}

extern "C" void BlendXBGR32(unsigned ink, unsigned char coverage, unsigned char* pixel)
{
    // The unused byte comes first in memory.
    blendTriplet(ink >> 8, coverage, pixel + 1);
    pixel[0] = 0;
}

// RGB555 bit 15 carries no color. Always clear it instead of inheriting
// whatever happened to occupy the original stack temporary.
extern "C" void BlendRGB555(unsigned ink, unsigned char coverage, unsigned short* pixel)
{
    const auto* scale = backgroundScale(coverage);
    unsigned value = *pixel;
    unsigned r = ((ink >> 10) + scale[(value >> 10) & 31]) & 31;
    unsigned g = ((ink >> 5) + scale[(value >> 5) & 31]) & 31;
    unsigned b = (ink + scale[value & 31]) & 31;
    *pixel = static_cast<unsigned short>((r << 10) | (g << 5) | b);
}

template<unsigned greenBits>
static __forceinline void blendPalette(const unsigned char* font, unsigned char level,
                                      unsigned short* out, unsigned char index,
                                      const unsigned short* background)
{
    constexpr unsigned redShift = greenBits + 5;
    constexpr unsigned greenMask = (1 << greenBits) - 1;
    const auto* color = font + 0xa8 + 3 * index;
    const auto* ink = static_cast<const unsigned char*>(fontIntensity.tables[level]);
    unsigned char remaining = static_cast<unsigned char>(font[0x3e0] - level);
    const auto* scale = static_cast<const unsigned char*>(fontIntensity.tables[remaining]);
    unsigned value = *background;
    unsigned r = (ink[color[2] >> 3] + scale[(value >> redShift) & 31]) & 31;
    unsigned g = (ink[color[1] >> (8 - greenBits)] + scale[(value >> 5) & greenMask]) & greenMask;
    unsigned b = (ink[color[0] >> 3] + scale[value & 31]) & 31;
    *out = static_cast<unsigned short>((r << redShift) | (g << 5) | b);
}

extern "C" void BlendPixel555(const unsigned char* font, unsigned char level,
                              unsigned short* out, unsigned char index, const unsigned short* background)
{
    blendPalette<5>(font, level, out, index, background);
}

extern "C" void BlendPixel565(const unsigned char* font, unsigned char level,
                              unsigned short* out, unsigned char index, const unsigned short* background)
{
    blendPalette<6>(font, level, out, index, background);
}

static __forceinline void blendPaletteTriplet(const unsigned char* font, unsigned char level,
                                              unsigned char* out, unsigned char index,
                                              const unsigned char* background)
{
    const auto* color = font + 0xa8 + 3 * index;
    const auto* ink = static_cast<const unsigned char*>(fontIntensity.tables[level]);
    unsigned char remaining = static_cast<unsigned char>(font[0x3e0] - level);
    const auto* scale = static_cast<const unsigned char*>(fontIntensity.tables[remaining]);
    unsigned char b = static_cast<unsigned char>(ink[color[0]] + scale[background[0]]);
    unsigned char g = static_cast<unsigned char>(ink[color[1]] + scale[background[1]]);
    unsigned char r = static_cast<unsigned char>(ink[color[2]] + scale[background[2]]);
    out[0] = b;
    out[1] = g;
    out[2] = r;
}

extern "C" void BlendPixelBGR24(const unsigned char* font, unsigned char level,
                                unsigned char* out, unsigned char index, const unsigned char* background)
{
    blendPaletteTriplet(font, level, out, index, background);
}

extern "C" void BlendPixelXBGR32(const unsigned char* font, unsigned char level,
                                 unsigned char* out, unsigned char index, const unsigned char* background)
{
    blendPaletteTriplet(font, level, out + 1, index, background + 1);
    out[0] = 0;
}
