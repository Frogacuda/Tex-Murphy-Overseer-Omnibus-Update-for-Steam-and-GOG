#pragma once
#include <cstddef>
#include <cstdint>

// Byte layout shared by the Canvas methods and the presentation adapter.
// Fields here are non-owning. Storage and lock ownership stay with the
// constructors in canvas-storage.inl. Keep unknown words opaque.
namespace raster {
struct CanvasRecord {
    unsigned char *methods, *lock;
    int width, height, bits, stride;
    int originX, originY;
    int clip[4], bounds[4];
    unsigned borrowed;
    unsigned char *pixels;
    int *rows;
    int penX, penY;
    unsigned reserved54;
    int filled;
    unsigned short linePattern, flags;
    unsigned reserved60;
    unsigned char *font;
    unsigned reserved68[4];
    unsigned short *depthBuffer;
    void *backing;
    unsigned reserved80[4];
    std::uint32_t ink;
    unsigned char *palette, *source;
    unsigned reserved9c[2];
    int scaleX, phaseX, inverseX, scaleY, phaseY, inverseY;
    unsigned wrapX, wrapY;
    int swapChannels, padFirst;
    unsigned reservedCC[2];
    std::uint32_t key;
    unsigned short depth, reservedDA;
    unsigned fraction;
    int step;
    unsigned phase, amount;
    std::uint32_t *nextSource;
    unsigned char *sourcePalette, *sourcePixels;
};
static_assert(sizeof(CanvasRecord) == 0xf8);
static_assert(offsetof(CanvasRecord, pixels) == 0x44 && offsetof(CanvasRecord, flags) == 0x5e);
static_assert(offsetof(CanvasRecord, depthBuffer) == 0x78 && offsetof(CanvasRecord, ink) == 0x90);
static_assert(offsetof(CanvasRecord, scaleX) == 0xa4 && offsetof(CanvasRecord, padFirst) == 0xc8);
static_assert(offsetof(CanvasRecord, key) == 0xd4 && offsetof(CanvasRecord, depth) == 0xd8);
static_assert(offsetof(CanvasRecord, phase) == 0xe4 && offsetof(CanvasRecord, nextSource) == 0xec);

inline CanvasRecord& state(unsigned char *canvas)
{
    return *reinterpret_cast<CanvasRecord *>(canvas);
}
}
