#pragma once
struct ArchiveCodes {
    int limit, next, handle, reserved;
    unsigned short* prefix;
    unsigned char* output;
    int first;
    unsigned char* block;
    int width, end, leading;
    unsigned char* input;
    int bit, clear, previous;
    unsigned char* suffix;
    int bytes;
    unsigned char* top;
    int bits, encoded, remaining;
};
static_assert(sizeof(ArchiveCodes) == 0x54);
extern "C" {
    extern ArchiveCodes archiveCodes;
    extern int archiveBaseBits, archiveInMemory;
    extern unsigned char archiveStack[8192];
}
