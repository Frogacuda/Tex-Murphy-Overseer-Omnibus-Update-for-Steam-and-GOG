extern "C" {
unsigned IntegerMagnitude(int value)
{
    return value < 0 ? 0u - unsigned(value) : unsigned(value);
}

int IntegerSign(int value) { return (value > 0) - (value < 0); }

unsigned char RotatePatternBit(unsigned short* pattern)
{
    const unsigned bits = *pattern;
    *pattern = static_cast<unsigned short>((bits >> 1) | (bits << 15));
    return static_cast<unsigned char>(bits & 1);
}

} // extern "C"

#include "bit-reader.h"

unsigned BitReader::shiftPairLeft(unsigned high, unsigned low, unsigned count)
{
    count &= 31;
    return count ? (high << count) | (low >> (32 - count)) : high;
}

unsigned BitReader::shiftPairRight(unsigned low, unsigned high, unsigned count)
{
    count &= 31;
    return count ? (low >> count) | (high << (32 - count)) : low;
}

// MSVC's x86 intrinsic keeps the 64-bit dividend and the signed 32-bit
// quotient of IDIV. Division truncates toward zero even for negative inputs.
extern "C" int __cdecl _div64(__int64, int, int*);
#pragma intrinsic(_div64)

extern "C" int FixedQuotient(int value, int divisor)
{
    int remainder;
    return _div64(static_cast<__int64>(value) * 65536, divisor, &remainder);
}
