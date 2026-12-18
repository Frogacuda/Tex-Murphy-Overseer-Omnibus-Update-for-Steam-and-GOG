#pragma once
#include "wave_layout.h"
#include <mmsystem.h>
#include "../diagnostics.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <thread>
#include <xmmintrin.h>

namespace playback
{
using Microsoft::WRL::ComPtr;
using Time = std::chrono::steady_clock;
using Frame = unsigned long long;
constexpr unsigned rate = 48000;
constexpr unsigned quantum = rate / 100;
struct Bus;
struct Source
{
    std::shared_ptr<Bus> bus;
    Source *nextSource = nullptr;
    Source() = default;
    Source(const Source &) = delete;
    bool attach();
    void detach();
    virtual void mix(float *,unsigned,unsigned,Frame,Frame) = 0;
};

// Windows may issue callbacks on arbitrary COM threads. Only flag a change.
// The audio thread owns activation, rendering and disposal of the endpoint.
struct Notifications final : IMMNotificationClient
{
    std::atomic<ULONG> refs{1};
    std::atomic<bool> changed{false};
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void **out) override
    {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (id != __uuidof(IUnknown) && id != __uuidof(IMMNotificationClient)) return E_NOINTERFACE;
        *out = static_cast<IMMNotificationClient *>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override
    {
        ULONG n = --refs;
        if (!n) delete this;
        return n;
    }
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow flow,ERole role,LPCWSTR) override
    {
        if (flow == eRender && role == eMultimedia) changed = true;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR,DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR,const PROPERTYKEY) override { return S_OK; }
};

struct Endpoint
{
    ComPtr<IAudioClient> client;
    ComPtr<IAudioRenderClient> render;
    ComPtr<IAudioClock> clock;
    UINT32 capacity = 0;
    UINT64 frequency = 0;
    unsigned channels = 2;
    bool open(IMMDeviceEnumerator *devices, bool surround)
    {
#ifdef OVERSEER_AUDIO_TEST
        if (GetEnvironmentVariableW(L"OV_TEST_NO_DEVICE",nullptr,0)) return false;
#endif
        ComPtr<IMMDevice> device;
        if (!devices || FAILED(devices->GetDefaultAudioEndpoint(eRender,eMultimedia,&device))) return false;
        unsigned layout = 0, hz = 0;
        // Shared-mode conversion keeps the game timeline at 48 kHz even
        // when switching between 44.1 kHz headphones and a surround sink.
        for (bool retryStereo = false;; retryStereo = true)
        {
            ComPtr<IAudioClient> candidate;
            if (FAILED(device->Activate(__uuidof(IAudioClient),CLSCTX_INPROC_SERVER,nullptr,
                                        reinterpret_cast<void **>(candidate.GetAddressOf())))) return false;
            if (!retryStereo)
            {
                hz = overseer::endpointRate(candidate.Get(), layout);
                if (!surround) layout = 0;
            }
            else layout = 0;
            auto fmt = overseer::waveFormat(rate,layout,true);
            DWORD flags = AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;
            if (FAILED(candidate->Initialize(AUDCLNT_SHAREMODE_SHARED,flags,600000,0,&fmt.Format,nullptr)))
            {
                if (layout) continue;
                return false;
            }
            if (FAILED(candidate->GetBufferSize(&capacity)) || !capacity ||
                FAILED(candidate->GetService(IID_PPV_ARGS(&render))) ||
                FAILED(candidate->GetService(IID_PPV_ARGS(&clock))) ||
                FAILED(clock->GetFrequency(&frequency)) || !frequency ||
                FAILED(candidate->Start())) return false;
            channels = layout ? 6 : 2;
            client = candidate;
            diagnostics::log("WASAPI default endpoint %u Hz, %u channels",hz,channels);
            return true;
        }
        return false;
    }
    void close()
    {
        if (client) client->Stop();
        clock.Reset();
        render.Reset();
        client.Reset();
    }
};

struct Bus
{
    std::mutex gate;
    Source *first = nullptr;
    Frame written = 0, played = 0;
    Time::time_point sampled = Time::now();
    std::atomic<bool> stop{false};
#ifdef OVERSEER_AUDIO_TEST
    std::atomic<bool> online{false}, invalidate{false};
    std::atomic<unsigned> opens{0};
#endif
    std::thread worker;
    Bus() : worker([this]{ run(); }) {}
    ~Bus() { stop = true; worker.join(); }

    // Interpolate between device samples but never report unsubmitted PCM.
    Frame now()
    {
        std::lock_guard<std::mutex> guard(gate);
        auto us = std::chrono::duration_cast<std::chrono::microseconds>(Time::now()-sampled).count();
        return std::min(written,played+Frame(std::max(0LL,us))*rate/1000000);
    }
    void supply(float *dst,unsigned frames,unsigned channels,Frame at)
    {
        std::lock_guard<std::mutex> guard(gate);
        played = std::clamp(at,played,written);
        sampled = Time::now();
        std::fill_n(dst,frames*channels,0.f);
        for (auto s=first; s; s=s->nextSource) s->mix(dst,frames,channels,written,played);
        for (unsigned i=0; i<frames*channels; ++i) dst[i]=std::clamp(dst[i],-1.f,1.f);
        written += frames;
    }
    void run()
    {
        using namespace std::chrono;
        SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL);
        _mm_setcsr(_mm_getcsr()|0x8040);
        HRESULT com = CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        ComPtr<IMMDeviceEnumerator> devices;
        ComPtr<Notifications> notices;
        notices.Attach(new Notifications);
        bool registered = false, surround = false;
        Endpoint sink;
        Frame origin = 0, previous = 0;
        auto retry = Time::now(), due = retry, progress = retry, submittedAt = retry;
        bool fine = timeBeginPeriod(1)==TIMERR_NOERROR;
        while (!stop)
        {
            auto t = Time::now();
#ifdef OVERSEER_AUDIO_TEST
            if (invalidate.exchange(false))
                notices->OnDefaultDeviceChanged(eRender,eMultimedia,nullptr);
#endif
            if (notices->changed.exchange(false) || surround != overseer::requestSurround.load())
            {
                sink.close();
#ifdef OVERSEER_AUDIO_TEST
                online=false;
#endif
                retry = due = t;
            }
            if (!sink.client && t >= retry)
            {
                surround = overseer::requestSurround.load();
                if (!devices && SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,
                        CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&devices))))
                    registered = SUCCEEDED(devices->RegisterEndpointNotificationCallback(notices.Get()));
                if (sink.open(devices.Get(),surround))
                {
#ifdef OVERSEER_AUDIO_TEST
                    online=true;
                    ++opens;
#endif
                    origin = previous = written;
                    submittedAt = progress = Time::now();
                }
                else
                {
                    sink.close();
                    retry = t+seconds(1);
                }
            }
            if (!sink.client)
            {
                // No output. Keep cue callbacks, score markers and movies moving.
                if (t >= due)
                {
                    float scratch[quantum*2];
                    supply(scratch,quantum,2,written);
                    due = std::max(due+milliseconds(10),t-milliseconds(50));
                }
                Sleep(2);
                continue;
            }
            UINT32 queued=0;
            UINT64 position=0;
            bool ok = SUCCEEDED(sink.client->GetCurrentPadding(&queued)) && queued<=sink.capacity &&
                      SUCCEEDED(sink.clock->GetPosition(&position,nullptr));
            Frame at = origin + Frame(double(position)*rate/sink.frequency);
            if (at>previous) { previous=at; progress=t; }
            if (t-progress > milliseconds(500) || t-submittedAt > milliseconds(500)) ok=false;
            // Poll short of the device period. A stalled driver cannot strand
            // the worker on an event that will never arrive.
            if (ok && queued < std::min(sink.capacity,3*quantum))
            {
                UINT32 n = std::min(quantum,sink.capacity-queued);
                BYTE *data = nullptr;
                ok = SUCCEEDED(sink.render->GetBuffer(n,&data));
                if (ok)
                {
                    supply(reinterpret_cast<float *>(data),n,sink.channels,at);
                    ok = SUCCEEDED(sink.render->ReleaseBuffer(n,0));
                    if (ok) submittedAt=t;
                }
            }
            else Sleep(2);
            if (!ok)
            {
#ifdef OVERSEER_AUDIO_TEST
                online=false;
#endif
                diagnostics::log("Endpoint lost, advancing on silent clock");
                sink.close();
                due = Time::now();
                retry = due+milliseconds(250);
            }
        }
        sink.close();
        if (registered) devices->UnregisterEndpointNotificationCallback(notices.Get());
        devices.Reset();
        notices.Reset();
        if (fine) timeEndPeriod(1);
        if (SUCCEEDED(com)) CoUninitialize();
    }
};
inline bool Source::attach()
{
    if (bus) return true;
    static std::weak_ptr<Bus> shared;
    static std::mutex mutex;
    std::lock_guard<std::mutex> owner(mutex);
    bus = shared.lock();
    if (!bus) shared = bus = std::make_shared<Bus>();
    std::lock_guard<std::mutex> guard(bus->gate);
    nextSource = bus->first;
    bus->first = this;
    return true;
}
inline void Source::detach()
{
    if (!bus) return;
    auto keep = bus;
    std::lock_guard<std::mutex> guard(keep->gate);
    auto link = &keep->first;
    while (*link && *link!=this) link=&(*link)->nextSource;
    if (*link) *link=nextSource;
    bus.reset();
}

// PCM storage stays with its producer until the device clock passes the
// block's final frame. No allocation or file I/O in the render callback.
struct Voice : Source
{
    struct Block
    {
        const short *samples;
        unsigned frames, channels;
        Frame end;
    };
    std::array<Block,128> blocks{};
    unsigned head=0, count=0, rendered=0;
    Frame retired=0, submitted=0;
    HANDLE wake=nullptr;
    bool paused=false;
    ~Voice() { close(); }
    void close()
    {
        detach();
        head=count=rendered=0;
        submitted=retired=0;
        paused=false;
        wake=nullptr;
    }
    void start(HANDLE event=nullptr) { wake=event; attach(); }
    void pause(bool value)
    {
        if (!bus) return;
        std::lock_guard<std::mutex> guard(bus->gate);
        paused=value;
    }
    // Start the movie timeline at the first writable frame. Audio already
    // queued for other voices must play before the first movie sample.
    Frame resumeAt()
    {
        std::lock_guard<std::mutex> guard(bus->gate);
        paused=false;
        return bus->written;
    }
    Frame enqueue(const short *data,unsigned frames,unsigned channels)
    {
        std::lock_guard<std::mutex> guard(bus->gate);
        if (count==blocks.size()) return 0;
        blocks[(head+count++)%blocks.size()]={data,frames,channels,0};
        return ++submitted;
    }
    Frame completed()
    {
        std::lock_guard<std::mutex> guard(bus->gate);
        return retired;
    }
    void mix(float *dst,unsigned n,unsigned channels,Frame output,Frame played) override
    {
        while (rendered && blocks[head].end<=played)
        {
            ++retired;
            --count;
            --rendered;
            head=(head+1)%blocks.size();
            if (wake) SetEvent(wake);
        }
        if (paused) return;
        while (n && rendered<count)
        {
            auto &b=blocks[(head+rendered)%blocks.size()];
            unsigned take=std::min(n,b.frames);
            for (unsigned i=0;i<take;++i)
            {
                auto p=b.samples;
                if (b.channels==6 && channels==2)
                {
                    for (unsigned c=0;c<2;++c)
                        dst[c]+=(p[c]+.70710678f*(p[2]+p[c+4]))/(32768.f*2.41421356f);
                }
                else for (unsigned c=0;c<b.channels;++c) dst[c]+=p[c]/32768.f;
                dst+=channels;
                b.samples+=b.channels;
            }
            b.frames-=take;
            n-=take;
            output+=take;
            if (!b.frames) { b.end=output; ++rendered; }
        }
    }
};
}
