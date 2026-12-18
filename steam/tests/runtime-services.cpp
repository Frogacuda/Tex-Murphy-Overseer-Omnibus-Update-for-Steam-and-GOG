#define _CRT_SECURE_NO_WARNINGS
#include "../game/runtime-services.h"
#include <cassert>
#include <cmath>
#include <cstring>
#include <direct.h>
#include <process.h>
#include <float.h>

// Exercise the exact layout and calls made by the resource readers.
static void files() {
    char path[80];
    gameFormat(path, "runtime-%08x.tmp", _getpid());
    assert(_access(path, 0) == -1);
    assert(!gameOpen(path, "rb"));
    GameStream* out = gameOpen(path, "wb");
    assert(out && gamePrint(out, "%s%03d\r\n", "A.", 58) == 7);
    assert(!gameClose(out));
    struct _stat32 info{};
    assert(!gameStat(path, &info) && info.st_size == 7);
    _finddata32_t data{};
    int h = gameFindFirst(path, &data);
    assert(h != -1 && !strcmp(path, data.name) && data.size == 7);
    assert(gameFindNext(h, &data) == -1 && !gameFindClose(h));
    GameStream* in = gameOpen(path, "rb");
    GameStream* other = gameOpen(path, "rt");
    assert(in && other && in->descriptor != other->descriptor);
    assert(_filelength(in->descriptor) == 7);
    char bytes[16]{};
    assert(gameRead(bytes, 1, 2, in) == 2 && _filelength(in->descriptor) == 7);
    assert(gameRead(bytes+2, 1, 10, in) == 5 && !strcmp(bytes, "A.058\r\n"));
    assert(!gameRead(bytes, 1, 1, in) && !gameClose(in));
    assert(gameLine(bytes, sizeof bytes, other) && !strcmp(bytes, "A.058\n"));
    assert(!gameLine(bytes, sizeof bytes, other) && !gameClose(other));
    assert(!remove(path) && gameFindFirst(path, &data) == -1);
    unsigned hex = 0;
    assert(gameScan("AbC", "%x", &hex) == 1 && hex == 0xabc);
    __time32_t now = 0;
    assert(gameTime(&now) > 0 && gameLocalTime(&now));
}

extern "C" void legacyFrame(void (*callback)());
static int cleanups;
extern "C" void recordCleanup() { ++cleanups; }
static int order[8], count, failAt, failDestroy;
static void __fastcall construct(int* element, void*) {
    if (*element == failAt) throw *element;
}
static void __fastcall destroy(int* element, void*) {
    order[count++] = *element;
    if (*element == failDestroy) throw *element;
}

static void lifetime() {
    int values[] = {1,2,3,4};
    auto data = reinterpret_cast<char*>(values);
    auto ctor = reinterpret_cast<GameElement>(construct);
    auto dtor = reinterpret_cast<GameElement>(destroy);
    gameConstructVector(data, 4, 4, ctor, dtor);
    gameDestroyVector(data, 4, 4, dtor);
    assert(count == 4 && order[0] == 4 && order[3] == 1);
    count = 0;
    failAt = 3;
    try {
        gameConstructVector(data, 4, 4, ctor, dtor);
        assert(false);
    } catch (int value) {
        assert(value == 3 && count == 2 && order[0] == 2 && order[1] == 1);
    }
    count = 0;
    failDestroy = 3;
    try {
        gameDestroyVector(data, 4, 4, dtor);
        assert(false);
    } catch (int value) {
        assert(value == 3 && count == 4 && order[0] == 4 && order[3] == 1);
    }
    try {
        legacyFrame([]{ throw 42; });
        assert(false);
    } catch (int value) {
        assert(value == 42 && cleanups == 1);
    }
}

extern "C" void _CIsqrt(), _CIsin(), _CIcos(), _CItan(), _CIatan();
static double intrinsic(double x, void (*fn)()) {
    double result, sentinel;
    __asm {
        fld1
        fld x
        call fn
        fstp result
        fstp sentinel
    }
    assert(sentinel == 1);
    return result;
}

static void math() {
    _controlfp(_PC_53, _MCW_PC);
    for (int i = -4096; i <= 4096; ++i) {
        double x = i / 1024.0;
        double s, c, t, a, root;
        __asm {
            fld x
            fsin
            fstp s
            fld x
            fcos
            fstp c
            fld x
            fptan
            fstp st(0)
            fstp t
            fld x
            fld1
            fpatan
            fstp a
            fld x
            fabs
            fsqrt
            fstp root
        }
        assert(std::abs(intrinsic(x, _CIsin) - s) < 1e-14);
        assert(std::abs(intrinsic(x, _CIcos) - c) < 1e-14);
        assert(std::abs(intrinsic(x, _CItan) - t) <= 1e-12 * (1+std::abs(t)));
        assert(std::abs(intrinsic(x, _CIatan) - a) < 1e-14);
        assert(intrinsic(std::abs(x), _CIsqrt) == root);
    }
}

int main() {
    files();
    lifetime();
    math();
    std::puts("Verified game stream layout, search, dates, vector unwinding, VC4 frames and x87 math.");
}
