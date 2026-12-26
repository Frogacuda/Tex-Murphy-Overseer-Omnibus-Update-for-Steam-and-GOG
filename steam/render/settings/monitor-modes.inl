struct MonitorChoice
{
    std::wstring key;
    std::string name;
    RECT bounds, work;
    std::vector<std::pair<unsigned, unsigned>> modes;
};
std::vector<MonitorChoice> monitors;
BOOL CALLBACK collectMonitor(HMONITOR handle, HDC, LPRECT, LPARAM)
{
    MONITORINFOEXW info{};
    info.cbSize = sizeof info;
    if (!GetMonitorInfoW(handle, &info))
        return TRUE;
    DISPLAY_DEVICEW panel{};
    panel.cb = sizeof panel;
    EnumDisplayDevicesW(info.szDevice, 0, &panel, 0);
    char name[128]{};
    WideCharToMultiByte(CP_ACP, 0, panel.DeviceString, -1, name, sizeof name, nullptr, nullptr);
    auto r = info.rcMonitor;
    MonitorChoice m{info.szDevice, name, r, info.rcWork, {{unsigned(r.right - r.left), unsigned(r.bottom - r.top)}}};
    DEVMODEW mode{};
    mode.dmSize = sizeof mode;
    for (DWORD i = 0; EnumDisplaySettingsW(info.szDevice, i, &mode); ++i)
    {
        if (mode.dmBitsPerPel != 32 || mode.dmPelsWidth < 640 || mode.dmPelsHeight < 480 ||
            (mode.dmDisplayFlags & DM_INTERLACED))
            continue;
        std::pair<unsigned, unsigned> size{mode.dmPelsWidth, mode.dmPelsHeight};
        if (std::find(m.modes.begin(), m.modes.end(), size) == m.modes.end())
            m.modes.push_back(size);
    }
    std::sort(m.modes.begin() + 1, m.modes.end(), std::greater<>());
    if (info.dwFlags & MONITORINFOF_PRIMARY)
        monitors.insert(monitors.begin(), m);
    else
        monitors.push_back(m);
    return TRUE;
}
void refreshMonitors()
{
    auto old = std::move(monitors);
    monitors.clear();
    EnumDisplayMonitors(nullptr, nullptr, collectMonitor, 0);
    if (monitors.empty())
        monitors = std::move(old);
}
struct Presentation
{
    bool trilinear = true, msaa = true, cubic = true, expand = false, aniso = true, warp = false, classic = false;
    bool surround = false;
    enum { windowed, exclusive, borderless };
    static constexpr int neutralGamma = 50, maxGamma = 100;
    int gamma = neutralGamma, mode = borderless;
    std::wstring monitor;
    unsigned width = 0, height = 0;

    void nativeSize() { width = height = 0; }
    void selectMonitor(const std::wstring &key)
    {
        monitor = key;
        nativeSize();
    }
    void resetBasic()
    {
        classic = Presentation{}.classic;
        mode = borderless;
        nativeSize();
    }
    void resetAdvanced()
    {
        const Presentation defaults;
        trilinear = defaults.trilinear;
        msaa = defaults.msaa;
        aniso = defaults.aniso;
        warp = defaults.warp;
        surround = defaults.surround;
    }
    void setGamma(int value) { gamma = std::clamp(value, 0, maxGamma); }
    void setTrilinear(bool enabled)
    {
        trilinear = enabled;
        if (!enabled) aniso = false;
    }
    void setAnisotropy(bool enabled)
    {
        aniso = enabled;
        if (enabled) trilinear = true;
    }
    // Software rendering masks hardware preferences without erasing them.
    bool useMSAA() const { return !warp && msaa; }
    bool useAnisotropy() const { return !warp && trilinear && aniso; }

    int screen() const
    {
        for (int i = 0; i < int(monitors.size()); ++i)
            if (monitors[i].key == monitor)
                return i;
        return 0;
    }
    const MonitorChoice &panel() const
    {
        return monitors[screen()];
    }
    int resolution() const
    {
        auto &sizes = panel().modes;
        for (int i = 0; i < int(sizes.size()); ++i)
            if (sizes[i].first == width && sizes[i].second == height)
                return i;
        return 0;
    }
    auto size() const
    {
        return panel().modes[resolution()];
    }
    void apply(Gpu &gpu) const
    {
        gpu.trilinear = trilinear;
        gpu.anisotropic = !gpu.software && useAnisotropy();
        gpu.cubicMovies = cubic;
        gpu.expandMovieRange = expand;
        gpu.gammaPower = std::exp2(float(neutralGamma - gamma) / neutralGamma);
    }
    bool resetNeeded(const Presentation &p) const
    {
        return monitor != p.monitor || width != p.width || height != p.height || mode != p.mode || warp != p.warp ||
               useMSAA() != p.useMSAA();
    }
};
