#include "output.h"
#include "../diagnostics.h"
#include <cstdarg>
#include <cstdio>

namespace overseer
{
void trace(const char *fmt, ...)
{
    wchar_t file[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"OVERSEER_AUDIO_LOG", file, MAX_PATH);
    if (!n || n >= MAX_PATH)
        return;
    FILE *f = nullptr;
    if (_wfopen_s(&f, file, L"a") || !f)
        return;
    va_list args;
    va_start(args, fmt);
    vfprintf(f, fmt, args);
    va_end(args);
    fputc('\n', f);
    fclose(f);
}
bool Output::start()
{
    if (bus)
        return true;
    wchar_t value[32]{};
    auto option = [&](const wchar_t *key, int fallback, int hi) {
        auto n = GetEnvironmentVariableW(key, value, 32);
        if (!n || n >= 32)
            return fallback;
        wchar_t *end = nullptr;
        auto v = wcstol(value, &end, 10);
        return *end || v < 0 || v > hi ? fallback : int(v);
    };
    int decay = option(L"OVERSEER_ROOM_MS", 500, 3000);
    int wet = option(L"OVERSEER_ROOM_PERCENT", 20, 100);
    mixer.configureRate(playback::rate);
    mixer.setRoom(decay * .001f, wet * .01f);
    try { return attach(); }
    catch (...) { return false; }
}
void Output::mix(float *out,unsigned n,unsigned channels,playback::Frame,playback::Frame)
{
    float effects[playback::quantum*6];
    std::lock_guard<std::mutex> guard(lock);
    bool idle = mixer.completed.empty();
    mixer.render(effects,n,notify,channels==6);
    if (idle && !mixer.completed.empty()) SetEvent(refillWake);
    for (unsigned i=0; i<n*channels; ++i) out[i]+=effects[i];
}
Output::~Output()
{
    detach();
    if (refillWake) CloseHandle(refillWake);
}
} // namespace overseer
