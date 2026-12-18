#pragma once
#include <cctype>
#include <cstring>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <ctime>
#include <io.h>
#include <sys/stat.h>
#include <share.h>
#include <new>
#include <exception>

// Win32 game records use four-byte times, sizes, handles and pointers.
// Keep the host's time_t at its normal width.
static_assert(sizeof(void*) == 4);
static_assert(sizeof(_finddata32_t) == 280 && offsetof(_finddata32_t, name) == 20);
static_assert(sizeof(struct _stat32) == 36 && offsetof(struct _stat32, st_size) == 20);
static_assert(sizeof(tm) == 36);

// Five resource readers fetch the descriptor directly before _filelength.
// Never rely on the private layout of the UCRT stream.
struct GameStream {
    FILE* stream;
    unsigned reserved[3];
    int descriptor;
};
static_assert(offsetof(GameStream, descriptor) == 16);

using GameElement = void (__thiscall *)(void*);
extern "C" {
GameStream* gameOpen(const char* path, const char* mode) noexcept {
    if (!path || !mode) return nullptr;
    FILE* file = _fsopen(path, mode, _SH_DENYNO);
    if (!file) return nullptr;
    auto* result = new (std::nothrow) GameStream{file, {}, _fileno(file)};
    if (!result) std::fclose(file);
    return result;
}
int gameClose(GameStream* file) noexcept {
    if (!file) return EOF;
    int status = std::fclose(file->stream);
    delete file;
    return status;
}
size_t gameRead(void* destination, size_t size, size_t count, GameStream* file) noexcept {
    return file && size && count ? std::fread(destination, size, count, file->stream) : 0;
}
char* gameLine(char* text, int limit, GameStream* file) noexcept {
    return file && limit > 0 ? std::fgets(text, limit, file->stream) : nullptr;
}
int gamePrint(GameStream* file, const char* format, ...) noexcept {
    if (!file) return EOF;
    va_list args;
    va_start(args, format);
    int count = std::vfprintf(file->stream, format, args);
    va_end(args);
    return count;
}
int gameConsole(const char* format, ...) noexcept {
    va_list args;
    va_start(args, format);
    int count = std::vprintf(format, args);
    va_end(args);
    return count;
}
int gameFormat(char* destination, const char* format, ...) noexcept {
    va_list args;
    va_start(args, format);
    int count = std::vsprintf(destination, format, args);
    va_end(args);
    return count;
}
int gameScan(const char* text, const char* format, ...) noexcept {
    va_list args;
    va_start(args, format);
    int count = std::vsscanf(text, format, args);
    va_end(args);
    return count;
}
int gameFindFirst(const char* pattern, _finddata32_t* data) noexcept {
    return _findfirst32(pattern, data);
}
int gameFindNext(int search, _finddata32_t* data) noexcept {
    return search == -1 ? -1 : _findnext32(search, data);
}
int gameFindClose(int search) noexcept {
    return search == -1 ? -1 : _findclose(search);
}
int gameStat(const char* path, struct _stat32* data) noexcept {
    return _stat32(path, data);
}
__time32_t gameTime(__time32_t* value) noexcept { return _time32(value); }
tm* gameLocalTime(const __time32_t* value) noexcept {
    return value && *value >= 0 ? _localtime32(value) : nullptr;
}

// VC4 strncmp returns exactly -1, 0 or 1.
int gameComparePrefix(const char* left, const char* right, unsigned limit) noexcept {
    if (!limit) return 0;
    int order = std::strncmp(left, right, limit);
    return (order > 0) - (order < 0);
}
// Some callers pass signed chars. Case conversion in the original C locale
// leaves all values outside the ASCII range unchanged.
int gameUpper(int c) noexcept { return c >= 'a' && c <= 'z' ? c - 32 : c; }
int gameLower(int c) noexcept { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
int gameAlpha(int c) noexcept { return std::isalpha(static_cast<unsigned char>(c)); }
int gameDigit(int c) noexcept { return std::isdigit(static_cast<unsigned char>(c)); }
int gameSpace(int c) noexcept { return std::isspace(static_cast<unsigned char>(c)); }
int gameAlnum(int c) noexcept { return std::isalnum(static_cast<unsigned char>(c)); }

int gameAtExit(void (__cdecl *callback)()) noexcept { return std::atexit(callback); }

// VC4 array helpers receive thiscall callbacks and clean their own arguments.
// Unwind only completed elements, always in reverse order.
void __stdcall gameDestroyVector(char* data, unsigned stride, int count, GameElement destroy) {
    while (count > 0) {
        --count;
        try {
            destroy(data + count * stride);
        } catch (...) {
            try {
                while (count > 0) destroy(data + --count * stride);
            } catch (...) {
                std::terminate();
            }
            throw;
        }
    }
}
void __stdcall gameConstructVector(char* data, unsigned stride, int count,
                                   GameElement construct, GameElement destroy) {
    int done = 0;
    try {
        for (; done < count; ++done) construct(data + done * stride);
    } catch (...) {
        try {
            gameDestroyVector(data, stride, done, destroy);
        } catch (...) {
            std::terminate();
        }
        throw;
    }
}
}
