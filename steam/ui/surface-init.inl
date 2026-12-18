// The first argument arrives in ECX. An unused EDX argument preserves
// the stack and callee cleanup of the original thiscall entry points.
namespace surfaceInit {
using U32 = unsigned;
struct Surface {
    void* table;
    unsigned char state[0x84];
    void* reserved;
    unsigned char tail[0x6c];
};
static_assert(sizeof(Surface) == 0xf8, "Canvas layout");

#ifndef TEST_PIXEL_INIT
static unsigned char* address(unsigned va)
{
    return reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr)) + (va - 0x400000);
}

template<class Result = void, class... Args>
static Result invoke(unsigned va, void* self, Args... args)
{
    using Entry = Result(__thiscall*)(void*, Args...);
    return reinterpret_cast<Entry>(address(va))(self, args...);
}
#endif

enum Source { Blank, Buffer, Rows, Wrap };

template<unsigned Bits, Source Kind>
static void* init(Surface* self, void* table, U32 w, U32 h = 0, U32 rows = 0, U32 pixels = 0)
{
    // Wrap receives a surface handle instead of dimensions.
#ifdef TEST_PIXEL_INIT
    if (Kind == Wrap) surfaceWrap(self, 0, w);
    if (Kind == Blank) surfaceBlank(self, 0, w, h, Bits);
    if (Kind == Buffer) surfaceBuffer(self, 0, w, h, Bits, pixels);
    if (Kind == Rows) surfaceRows(self, 0, w, h, Bits, rows, pixels);
#else
    if (Kind == Wrap) invoke(0x4a23e9, self, w);
    if (Kind == Blank) invoke(0x4a1668, self, w, h, Bits);
    if (Kind == Buffer) invoke(0x4a1b32, self, w, h, Bits, pixels);
    if (Kind == Rows) invoke(0x4a1fbf, self, w, h, Bits, rows, pixels);
#endif
#if !defined(TEST_PIXEL_INIT) || defined(TEST_PIXEL_UNWIND)
    __try {
#endif
        self->table = table;
        self->reserved = nullptr;
#ifdef TEST_PIXEL_INIT
        surfaceRaster(self, 0, 0, ~0u);
        if (Bits == 8 && Kind != Wrap) surfaceIndexed(self, 0);
        if (Bits == 16) surfaceHigh(self, 0);
        if (Kind == Blank) surfaceClear(self, 0);
#else
        invoke<int>(0x4a3d76, self, 0, -1);
        if (Bits == 8 && Kind != Wrap) invoke(0x4b7d0c, self);
        if (Bits == 16) invoke(0x4ba6b7, self);
        if (Kind == Blank) invoke(0x4a3c56, self);
#endif
#if !defined(TEST_PIXEL_INIT) || defined(TEST_PIXEL_UNWIND)
    } __finally {
        if (AbnormalTermination()) {
#ifdef TEST_PIXEL_INIT
            surfaceDestroy(self, 0);
#else
            invoke(0x4a3a43, self);
#endif
        }
    }
#endif
    return self;
}

template<bool WithRows>
static void* create(unsigned constructor, U32 w, U32 h, U32 rows = 0, U32 pixels = 0)
{
#ifdef TEST_PIXEL_INIT
    void* block = surfaceAlloc(sizeof(Surface));
#else
    auto allocate = reinterpret_cast<void* (__cdecl*)(unsigned)>(address(0x424b65));
    void* block = allocate(sizeof(Surface));
#endif
    if (!block) return nullptr;
    void* result;
#if !defined(TEST_PIXEL_INIT) || defined(TEST_PIXEL_UNWIND)
    __try {
#endif
#ifdef TEST_PIXEL_INIT
        result = WithRows ? surfaceBuildRows(block, 0, w, h, rows, pixels) : surfaceBuild(block, 0, w, h);
#else
        result = WithRows ? invoke<void*>(constructor, block, w, h, rows, pixels) : invoke<void*>(constructor, block, w, h);
#endif
#if !defined(TEST_PIXEL_INIT) || defined(TEST_PIXEL_UNWIND)
    } __finally {
        if (AbnormalTermination()) {
#ifdef TEST_PIXEL_INIT
            releaseStorage(block);
#else
            reinterpret_cast<void (__cdecl*)(void*)>(address(0x424b8a))(block);
#endif
        }
    }
#endif
    return result;
}

#ifdef TEST_PIXEL_INIT
#define TABLE(bits, vt) tablePixelSurface##bits
#else
#define TABLE(bits, vt) address(vt)
#endif

#define SURFACE(bits, vt, blank, buffer, rowMap, wrap, make, makeRows) \
    extern "C" void* __fastcall pixelBlank##bits(Surface* s, U32, U32 w, U32 h) \
    { return init<bits, Blank>(s, TABLE(bits, vt), w, h); } \
    extern "C" void* __fastcall pixelBuffer##bits(Surface* s, U32, U32 w, U32 h, U32 p) \
    { return init<bits, Buffer>(s, TABLE(bits, vt), w, h, 0, p); } \
    extern "C" void* __fastcall pixelRows##bits(Surface* s, U32, U32 w, U32 h, U32 r, U32 p) \
    { return init<bits, Rows>(s, TABLE(bits, vt), w, h, r, p); } \
    extern "C" void* __fastcall pixelWrap##bits(Surface* s, U32, U32 handle) \
    { return init<bits, Wrap>(s, TABLE(bits, vt), handle); } \
    extern "C" void* __fastcall pixelCreate##bits(void*, U32, U32 w, U32 h) \
    { return create<false>(blank, w, h); } \
    extern "C" void* __fastcall pixelCreateRows##bits(void*, U32, U32 w, U32 h, U32 r, U32 p) \
    { return create<true>(rowMap, w, h, r, p); }
#include "surfaces.inc"
#undef SURFACE
#undef TABLE
}
