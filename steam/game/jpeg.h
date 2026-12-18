#pragma once
#include "bit-reader.h"
// The still-image decoder shares these packed tables with the IDCT and
// color conversion routines. Input words use JPEG network byte order.
#pragma pack(push, 1)
struct HuffTable {
    unsigned char counts[17], values[256];
    int minimum[17], maximum[18], base[17], quickLength[256];
    unsigned char quickValue[256];
};
static_assert(sizeof(HuffTable) == 0x6e1);

struct JpegComponent {
    unsigned char id, sampling, quantizer, tables;
    int predictor;
};

struct JpegReader : BitReader {
    unsigned reserved;
    const unsigned char* cursor;
    char gap[20];
    unsigned char precision;
    unsigned short height, width;
    unsigned char componentCount;
    int horizontal, vertical, blocks, across, down, units;
    void* buffer;
    int componentIndex[10];
    JpegComponent components[4];
    HuffTable dc[2], ac[2];
    float quantization[2][64];
    unsigned bits, available, restartInterval, marker, atMarker, untilRestart;
    int haveFrame, error;
    void* workspace;
    void releaseBuffers();
    void Restart();
    void Skip();

    __forceinline unsigned short readWord()
    {
        unsigned value = cursor[0] * 256 + cursor[1];
        cursor += 2;
        return static_cast<unsigned short>(value);
    }
    void Frame();
    void Scan();
    void Huffman();
    int ReadBits(int count);
    int DecodeSymbol(HuffTable* table);
};
#pragma pack(pop)
static_assert(sizeof(JpegReader) == 0x1e2e);
