#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "mixer.h"
#include "device.h"
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include <mutex>

namespace overseer
{
inline void notify(void *handle)
{
    SetEvent(handle);
}
void trace(const char *fmt, ...);
struct Output : playback::Source
{
    std::mutex lock;
    Mixer mixer;
    HANDLE refillWake = nullptr;
    bool allocated[profiles * voiceCount]{};
    bool start();
    ~Output();

  private:
    void mix(float *,unsigned,unsigned,playback::Frame,playback::Frame) override;
};
} // namespace overseer
