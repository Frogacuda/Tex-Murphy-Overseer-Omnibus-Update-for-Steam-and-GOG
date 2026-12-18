#pragma once
#include "layout.h"
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <wrl/client.h>

namespace overseer
{
// Query the same client that will render, even if the default device
// changes during startup. A failed query falls back to stereo.
inline unsigned endpointRate(IAudioClient *client, unsigned &mask)
{
    mask = 0;
    WAVEFORMATEX *fmt = nullptr;
    if (FAILED(client->GetMixFormat(&fmt)) || !fmt)
        return 0;
    unsigned hz = fmt->nSamplesPerSec;
    if (fmt->wFormatTag == WAVE_FORMAT_EXTENSIBLE && fmt->cbSize >= 22)
        mask = surroundMask(fmt->nChannels, reinterpret_cast<WAVEFORMATEXTENSIBLE *>(fmt)->dwChannelMask);
    CoTaskMemFree(fmt);
    return hz;
}
inline WAVEFORMATEXTENSIBLE waveFormat(unsigned rate, unsigned mask, bool floating = false)
{
    unsigned channels = mask ? 6 : 2;
    WAVEFORMATEXTENSIBLE format{};
    auto &fmt = format.Format;
    WORD bits = floating ? 32 : 16;
    WORD align = WORD(channels * bits / 8);
    WORD type = floating ? WAVE_FORMAT_IEEE_FLOAT : WAVE_FORMAT_PCM;
    fmt = {type, WORD(channels), rate, rate * align, align, bits, 0};
    if (mask)
    {
        fmt.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
        fmt.cbSize = 22;
        format.Samples.wValidBitsPerSample = bits;
        format.dwChannelMask = mask;
        format.SubFormat = {type, 0, 0x10, {0x80,0,0,0xaa,0,0x38,0x9b,0x71}};
    }
    return format;
}
} // namespace overseer
