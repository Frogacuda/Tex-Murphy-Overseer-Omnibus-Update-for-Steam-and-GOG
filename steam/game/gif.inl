#include "gif.h"

// The caller supplies an in-memory stream. Its sub-blocks have a one-byte
// length and a zero-length terminator.
extern "C" __declspec(noinline) int gifByte()
{
    return *gif.input++;
}

extern "C" __declspec(noinline) int gifBlock(unsigned char* out)
{
    int count = gifByte();
    for (int i = 0; i < count; ++i) out[i] = gif.input[i];
    gif.input += count;
    return count;
}

extern "C" __declspec(noinline) void finishGifBlocks()
{
    unsigned char scratch[256];
    while (gifBlock(scratch) > 0) {}
}

extern "C" void skipGifExtension()
{
    gifByte(); // extension label
    finishGifBlocks();
}

extern "C" void readGifPalette(int colors, unsigned char* out)
{
    for (int i = 0; i < colors; ++i) {
        *out++ = static_cast<unsigned char>(gifByte());
        *out++ = static_cast<unsigned char>(gifByte());
        *out++ = static_cast<unsigned char>(gifByte());
    }
}

extern "C" __declspec(noinline) void resetGifDictionary()
{
    gif.width = gif.depth + 1;
    gif.codeLimit = gif.clear * 2;
    gif.next = gif.clear + 2;
    gif.stack = gif.base;
}

extern "C" void beginGifCodes()
{
    gif.size = 2;
    gif.limit = gif.bit = gif.done = 0;
    gif.clear = 1 << gif.depth;
    gif.end = gif.clear + 1;
    gif.firstRead = 1;
    resetGifDictionary();
}

extern "C" __declspec(noinline) int readGifCode()
{
    while (gif.bit + gif.width > gif.limit) {
        if (gif.done) return gif.end;
        gif.block[0] = gif.block[gif.size - 2];
        gif.block[1] = gif.block[gif.size - 1];
        int count = gifBlock(gif.block + 2);
        if (!count) {
            gif.done = 1;
            return gif.end;
        }
        gif.bit += 16 - gif.limit;
        gif.size = count + 2;
        gif.limit = gif.size * 8;
    }
    auto bytes = gif.block + (gif.bit >> 3);
    int bits = bytes[0] | (bytes[1] << 8) | (bytes[2] << 16);
    int code = (bits >> (gif.bit & 7)) & ((1 << gif.width) - 1);
    gif.bit += gif.width;
    return code;
}

static __forceinline int firstGifSymbol()
{
    int code;
    do { code = readGifCode(); } while (code == gif.clear);
    if (code >= gif.clear) { gif.done = 1; return -1; }
    return gif.first = gif.previous = code;
}

extern "C" int readGifPixel()
{
    if (gif.done) return -1;
    if (gif.firstRead) {
        gif.firstRead = 0;
        return firstGifSymbol();
    }
    if (gif.stack > gif.base) return *--gif.stack;

    int code = readGifCode();
    if (code == gif.clear) {
        resetGifDictionary();
        return firstGifSymbol();
    }
    if (code == gif.end) {
        if (!gif.done) finishGifBlocks();
        gif.done = 1;
        return -1;
    }

    if (code > gif.next) { gif.done = 1; return -1; }
    int incoming = code;
    if (code >= gif.next) {
        *gif.stack++ = static_cast<unsigned char>(gif.first);
        code = gif.previous;
    }
    // Follow the prefix chain backwards. Remaining pixels are popped on
    // later calls before another code is consumed.
    while (code >= gif.clear) {
        *gif.stack++ = gif.suffix[code];
        code = gif.prefix[code];
    }
    gif.first = code;
    if (gif.next < 4096) {
        gif.prefix[gif.next] = static_cast<unsigned short>(gif.previous);
        gif.suffix[gif.next++] = static_cast<unsigned char>(gif.first);
        if (gif.next >= gif.codeLimit && gif.width < 12) {
            ++gif.width;
            gif.codeLimit *= 2;
        }
    }
    gif.previous = incoming;
    return code;
}

// A short row historically fills its remaining pixels with index 255.
// The old diagnostic hook for a negative pixel was empty.
extern "C" void readGifRow(unsigned char* out)
{
    for (int left = gif.imageWidth; left > 0; --left)
        *out++ = static_cast<unsigned char>(readGifPixel());
}
