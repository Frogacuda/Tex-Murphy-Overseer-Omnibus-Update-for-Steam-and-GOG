// Deadlines are in monotonic nanoseconds. Count time already spent in the
// renderer, including vblank. Never accumulate a backlog after a stall.
struct GameplayPacer
{
    using Tick = int64_t;
    Tick period = 0, next = 0;
    static Tick now()
    {
        using namespace std::chrono;
        return duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
    }
    void configure(unsigned hz, unsigned divisor = 1)
    {
        if (!divisor || hz < 20ULL*divisor || hz > 1000ULL*divisor)
            hz = 60, divisor = 1;
        period = (1000000000LL * divisor + hz/2)/hz;
        next = 0;
    }
    // Match the active output by GDI name. A desktop-wide DWM rate can
    // belong to a different monitor. Keep the legacy fallback for Wine.
    static DISPLAYCONFIG_RATIONAL refresh(const wchar_t *name)
    {
        UINT32 paths = 0, modes = 0;
        if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &paths, &modes) || !paths || paths > 256 || modes > 1024)
            return {};
        std::vector<DISPLAYCONFIG_PATH_INFO> links(paths);
        std::vector<DISPLAYCONFIG_MODE_INFO> timings(modes);
        if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &paths, links.data(), &modes, timings.data(), nullptr))
            return {};
        for (UINT32 i=0; i<paths; ++i)
        {
            const auto &link = links[i];
            DISPLAYCONFIG_SOURCE_DEVICE_NAME source{};
            source.header = {DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof source,
                             link.sourceInfo.adapterId, link.sourceInfo.id};
            if (!DisplayConfigGetDeviceInfo(&source.header) && !_wcsicmp(source.viewGdiDeviceName, name))
                return link.targetInfo.refreshRate;
        }
        return {};
    }
    void ensure(HWND window)
    {
        if (period) return;
        MONITORINFOEXW info{};
        info.cbSize=sizeof info;
        DEVMODEW mode{};
        mode.dmSize=sizeof mode;
        if (window && GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&info))
            EnumDisplaySettingsW(info.szDevice,ENUM_CURRENT_SETTINGS,&mode);
        auto rate = info.szDevice[0] ? refresh(info.szDevice) : DISPLAYCONFIG_RATIONAL{};
        if (rate.Numerator && rate.Denominator) configure(rate.Numerator, rate.Denominator);
        else configure(mode.dmDisplayFrequency);
        diagnostics::log("Monitor %.3f Hz",1e9/double(period));
        report("Gameplay pacing %.2f Hz",1e9/double(period));
    }
    // Leave half a refresh for input jitter even on high-refresh displays.
    Tick paintInterval() const { return std::min<Tick>(7000000, period / 2); }
    Tick remaining(Tick t) const { return next > t ? next-t : 0; }
    void advance(Tick t)
    {
        // Absorb normal wake jitter without scheduling consecutive catch-up frames.
        next = (next && std::abs(t-next)<period/4 ? next : t) + period;
    }
    void pace(HWND window)
    {
        ensure(window);
        Tick t=now();
        Tick delay=remaining(t);
        if (delay>0)
        {
            struct Timer
            {
                HANDLE handle=CreateWaitableTimerExW(nullptr,nullptr,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                                    TIMER_MODIFY_STATE | SYNCHRONIZE);
                bool coarse=!handle && timeBeginPeriod(1)==TIMERR_NOERROR;
                ~Timer() { if (handle) CloseHandle(handle); if (coarse) timeEndPeriod(1); }
            };
            static Timer timer;
            LARGE_INTEGER due{};
            due.QuadPart=-(delay+99)/100;
            DWORD timeout=DWORD((delay+999999)/1000000);
            if (timer.handle && SetWaitableTimer(timer.handle,&due,0,nullptr,nullptr,FALSE))
                WaitForSingleObject(timer.handle,timeout+2);
            else
                Sleep(timeout);
            t=now();
        }
        advance(t);
    }
};
