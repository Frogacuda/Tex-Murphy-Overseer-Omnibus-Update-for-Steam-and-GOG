extern "C" {
// These conversion helpers preserve the upper byte above the packed word.
// The 565 routine takes its extra green bit from bit 8 of the input.
unsigned packRgb555(unsigned rgb)
{
    // Narrow shifts discard the low bits of the neighboring channel.
    // Use MSVC's little-endian register views to keep the tag byte intact.
    unsigned result = rgb >> 3;
    auto* bytes = reinterpret_cast<unsigned char*>(&result);
    bytes[0] <<= 3;
    auto* word = reinterpret_cast<unsigned short*>(&result);
    *word <<= 3;
    result >>= 5;
    *word >>= 1;
    return result;
}

unsigned packRgb565(unsigned rgb)
{
    return ((rgb >> 3) & 63) | ((rgb >> 5) & 0x7c0) |
           ((rgb >> 8) & 0xfff800);
}

unsigned reverseRgb24(unsigned rgb)
{
    return ((rgb & 255) << 16) | (rgb & 0xff00) | ((rgb >> 16) & 255);
}

void halfPixel(unsigned short* out, const unsigned short* in)
{
    *out = (*in & 0xf7de) >> 1;
}

unsigned readPackedBit(const unsigned* bits, unsigned index)
{
    return (bits[index / 32] >> (index & 31)) & 1;
}
}
