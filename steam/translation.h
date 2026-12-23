#pragma once
struct GifDecoder;
namespace gif_image { struct Functions; }

// Callers in methods.cpp build without C++ exception handling.
namespace translation {
void initialize(const char *arguments) noexcept;
bool active() noexcept;
unsigned track() noexcept;
void resource(int id, char *english, int capacity) noexcept;
void script(const char *member) noexcept;
const char *line(const unsigned char *base, const char *english, unsigned limit) noexcept;
bool answer(int resourceId, const char *english, const char *typed) noexcept;
const char *help(int id, bool title) noexcept;
const char *compatibilityWarning() noexcept;
const char *ui(const char *key, const char *english, unsigned limit) noexcept;
void dialog(int id, int index, char *caption) noexcept;
void picture(const char *path, const char *member, int width, int height,
             unsigned char *pixels, unsigned char *palette,
             GifDecoder &decoder, const gif_image::Functions &fn) noexcept;
const char *cue(const char *path, unsigned number) noexcept;
}
