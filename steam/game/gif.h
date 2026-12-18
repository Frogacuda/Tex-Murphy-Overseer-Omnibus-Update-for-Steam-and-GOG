#pragma once
// The decoder retains two bytes from the previous sub-block. They also
// occupy the end of the dictionary cursor before the first block arrives.
struct GifDecoder {
    int codeLimit, next;
    unsigned char block[260];
    unsigned char* input;
    int done;
    unsigned short* prefix;
    int firstRead, pass2, width, end, first;
    int imageWidth, bit, clear, previous, reserved;
    unsigned char* suffix;
    int imageHeight, pass3;
    unsigned char* pixels;
    int size;
    unsigned char* stack;
    int pass4, limit, row, depth;
    unsigned char* base;
};
static_assert(sizeof(GifDecoder) == 0x16c);
extern "C" GifDecoder gif;
