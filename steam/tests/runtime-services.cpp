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

void checkGameFrame(void (*callback)(), int& cleanups);
void checkGameMath(double x, double* values);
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
    int cleanups = 0;
    checkGameFrame([]{}, cleanups);
    assert(cleanups == 1);
    try {
        checkGameFrame([]{ throw 42; }, cleanups);
        assert(false);
    } catch (int value) {
        assert(value == 42 && cleanups == 2);
    }
}

static void math() {
    // Indirect calls keep MSVC from folding the reference functions
    // into the same x87 intrinsics as the IA32 translation unit.
    using Unary = double (*)(double);
    Unary volatile reference[] = {std::sin, std::cos, std::tan, std::atan, std::sqrt};
    unsigned previous = _controlfp(0, 0);
    _clearfp();
    _controlfp(_PC_53, _MCW_PC);
    for (int i = -4096; i <= 4096; ++i) {
        double x = i / 1024.0;
        double values[5]{};
        checkGameMath(x, values);
        assert(std::abs(values[0] - reference[0](x)) < 1e-14);
        assert(std::abs(values[1] - reference[1](x)) < 1e-14);
        double t = reference[2](x);
        assert(std::abs(values[2] - t) <= 1e-12 * (1+std::abs(t)));
        assert(std::abs(values[3] - reference[3](x)) < 1e-14);
        assert(values[4] == reference[4](std::abs(x)));
    }
    assert(!(_statusfp() & _SW_INVALID));
    _controlfp(previous, _MCW_PC);
}

int main() {
    files();
    lifetime();
    math();
    std::puts("Verified game stream layout, search, dates, vector unwinding, callback cleanup and x87 math.");
}
