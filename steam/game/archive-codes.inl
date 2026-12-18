#include "archive-codes.h"

// Each block has two bytes of lookbehind for codes spanning a read.
// Memory input already has those bytes immediately before the new block.
extern "C" int RefillArchiveCodes()
{
    auto& s = archiveCodes;
    int count = s.remaining < 8192 ? s.remaining : 8192;
    if (archiveInMemory) {
        s.block = s.input - 2;
        s.input += count;
    } else count = archiveRead(s.handle, s.block + 2, count);
    s.remaining -= count;
    if (s.encoded)
        for (int i = 0; i < count; ++i) s.block[i + 2] ^= 5;
    return count;
}

extern "C" void ResetArchiveCodes()
{
    auto& s = archiveCodes;
    s.width = archiveBaseBits + 1;
    s.limit = 2 * s.clear;
    s.next = s.clear + 2;
    s.top = archiveStack;
}

extern "C" void InitializeArchiveDecoder()
{
    auto& s = archiveCodes;
    s.bytes = 2;
    s.bits = s.bit = s.reserved = 0;
    s.clear = 1 << (archiveBaseBits & 31);
    s.end = s.clear + 1;
    s.first = 1;
    ResetArchiveCodes();
}

extern "C" int ReadArchiveCode()
{
    auto& s = archiveCodes;
    if (s.bit + s.width > s.bits) {
        if (!archiveInMemory) {
            s.block[0] = s.block[s.bytes - 2];
            s.block[1] = s.block[s.bytes - 1];
        }
        int count = RefillArchiveCodes();
        s.bit += 16 - s.bits;
        s.bytes = count + 2;
        s.bits = s.bytes * 8;
    }
    auto p = s.block + (s.bit >> 3);
    unsigned word = (unsigned(p[2]) << 16) | (p[1] << 8) | p[0];
    int code = (word >> (s.bit & 7)) & ((1u << s.width) - 1);
    s.bit += s.width;
    return code;
}

extern "C" int NextArchiveSymbol()
{
    auto& s = archiveCodes;
    if (s.first) {
        s.first = 0;
        int code;
        do code = ReadArchiveCode(); while (code == s.clear);
        return s.leading = s.previous = code;
    }
    if (s.top > archiveStack) return *--s.top;
    int code = ReadArchiveCode();
    if (code == s.clear) {
        ResetArchiveCodes();
        do code = ReadArchiveCode(); while (code == s.clear);
        return s.leading = s.previous = code;
    }
    if (code == s.end) return -1;

    // LZW can reference the entry currently being constructed.
    int original = code;
    if (code >= s.next) {
        *s.top++ = static_cast<unsigned char>(s.leading);
        code = s.previous;
    }
    while (code >= s.clear) {
        *s.top++ = s.suffix[code];
        code = s.prefix[code];
    }
    s.leading = code;
    if (s.next < 8192) {
        s.prefix[s.next] = static_cast<unsigned short>(s.previous);
        s.suffix[s.next++] = static_cast<unsigned char>(code);
        if (s.next >= s.limit && s.width < 13) {
            ++s.width;
            s.limit *= 2;
        }
    }
    s.previous = original;
    return code;
}

extern "C" int DecodeArchiveData(int handle, int size, unsigned char* output,
    unsigned char* buffer, unsigned short* dictionary, unsigned char* input,
    unsigned short memory, int, unsigned short encoded)
{
    auto& s = archiveCodes;
    s.handle = handle;
    s.remaining = size;
    s.input = input;
    archiveInMemory = memory;
    if (!memory) s.block = buffer;
    s.output = output;
    s.encoded = encoded;
    s.prefix = dictionary;
    s.suffix = reinterpret_cast<unsigned char*>(dictionary) + 16384;
    InitializeArchiveDecoder();
    int code;
    while ((code = NextArchiveSymbol()) != -1)
        if (code >= 0) *s.output++ = static_cast<unsigned char>(code);
    return int(s.output - output);
}
