void place(Display &d, Gpu &gpu, const Presentation &p)
{
    auto &monitor = p.panel();
    RECT r = monitor.bounds;
    DWORD style = WS_POPUP;
    if (p.mode == Presentation::windowed)
    {
        style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        RECT frame{};
        AdjustWindowRect(&frame, style, FALSE);
        auto work = monitor.work;
        LONG extraX = frame.right - frame.left, extraY = frame.bottom - frame.top;
        auto area = fit(std::max(1L, work.right - work.left - extraX), std::max(1L, work.bottom - work.top - extraY),
                        gpu.width, gpu.height);
        LONG w = std::min(LONG(gpu.width), LONG(area.w)) + extraX,
             h = std::min(LONG(gpu.height), LONG(area.h)) + extraY;
        LONG x = (work.left + work.right - w) / 2, y = (work.top + work.bottom - h) / 2;
        r = {x, y, x + w, y + h};
    }
    SetWindowLongPtrA(d.window, GWL_STYLE, style | WS_VISIBLE);
    require(!!SetWindowPos(d.window, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top,
                           SWP_FRAMECHANGED | SWP_SHOWWINDOW),
            "window");
    gpu.connect(d.window, p.mode == Presentation::exclusive);
    GetClientRect(d.window, &r);
    gpu.clientW = std::max(1L, r.right);
    gpu.clientH = std::max(1L, r.bottom);
    // DXGI may finish changing the client after the last WM_SIZE.
    // This also covers rejected settings and automatic rollback.
    d.applyClip();
    p.apply(gpu);
}
void prepare(Gpu &gpu, Presentation &p)
{
    auto [w, h] = p.size();
    gpu.allowMSAA = p.useMSAA();
    gpu.init(nullptr, w, h, p.warp);
    if (gpu.software)
    {
        p.warp = true;
        if (!menu.explicitCubic)
            p.cubic = false;
    }
    gpu.disconnect();
}
bool confirmMode()
{
    alignas(8) unsigned char box[0x118]{};
    game<P(__thiscall *)(P, const char *, const char *, unsigned)>(gameEntry::initGameMessage)(
        box, translation::ui("UI-KeepDisplay", "Keep these display settings? The previous display returns in 15 seconds unless you choose OK.", 320), translation::ui("UI-Display", "Display", 48),
        1);
    game<gameAbi::Method<void, int>>(0x4e66d7)(box, 15);
    int answer = game<gameAbi::Method<int>>(0x4e62dd)(box);
    game<gameAbi::Method<void>>(0x4e61f8)(box);
    return answer == 1;
}
void restoreTextures(const Display &d, Gpu &next)
{
    for (unsigned slot = 0; slot < d.images.size(); ++slot)
        if (d.gpu.textures[slot]) next.upload(slot, d.images[slot]);
    if (d.gpu.textures[Gpu::panorama]) corridor::upload(next, d.images);
}
// Run outside the activation callback. DXGI can send more window messages
// while switching modes. Preserve the CPU-side scene until a replacement works.
bool Display::recoverDisplay()
{
    if (!deviceLost)
    {
        restoreExclusive = false;
        BOOL exclusive = FALSE;
        if (::menu.saved.mode != Presentation::exclusive || !gpu.swap ||
            (SUCCEEDED(gpu.swap->GetFullscreenState(&exclusive,nullptr)) && exclusive))
            return true;
        try
        {
            gpu.disconnect();
            place(*this, gpu, ::menu.saved);
            return true;
        }
        catch (...) { deviceLost = true; }
    }
    if (GetTickCount64() < retryAt) return false;
    retryAt = GetTickCount64() + 1000;
    refreshMonitors();
    if (monitors.empty()) return false;
    for (int attempt=0; attempt<3; ++attempt)
    {
        auto choice = ::menu.saved;
        if (attempt == 1 && choice.mode != Presentation::exclusive) continue;
        if (attempt) choice.mode = Presentation::borderless;
        if (attempt == 2) choice.warp = true;
        Gpu next;
        try
        {
            prepare(next, choice);
            restoreTextures(*this, next);
            gpu.disconnect();
            place(*this, next, choice);
            if (hasScene)
            {
                next.submission = gpu.submission;
                next.draw(camera);
            }
            std::swap(next, gpu);
            deviceLost = restoreExclusive = false;
            retryAt = 0;
            pacer = {};
            report("Display recovered, mode %d software %d",choice.mode,choice.warp);
            return true;
        }
        catch (...) { next.disconnect(); }
    }
    report("Display unavailable, retrying");
    return false;
}
bool tryDisplay(Display &d)
{
    if (!menu.draft.resetNeeded(menu.saved))
        return true;
    bool hadScene = d.hasScene;
    Gpu next;
    try
    {
        prepare(next, menu.draft);
        restoreTextures(d, next);
    }
    catch (...)
    {
        return false;
    }
    d.busy = true;
    d.gpu.disconnect();
    std::swap(next, d.gpu);
    d.hasScene = false;
    try
    {
        place(d, d.gpu, menu.draft);
        d.busy = false;
        if (confirmMode())
            return true;
    }
    catch (...)
    {
        report("display change failed");
    }
    d.busy = true;
    d.gpu.disconnect();
    std::swap(next, d.gpu);
    d.hasScene = hadScene;
    try
    {
        place(d, d.gpu, menu.saved);
    }
    catch (...)
    {
        d.gpu.disconnect();
        menu.saved.mode = Presentation::borderless;
        menu.saved.monitor.clear();
        try { place(d,d.gpu,menu.saved); }
        catch (...)
        {
            d.deviceLost = true;
            diagnostics::log("Display rollback deferred");
        }
    }
    d.busy = false;
    return false;
}
void startDisplay(Display &d)
{
    menu.start();
    overseer::requestSurround.store(menu.saved.surround);
    try
    {
        prepare(d.gpu, menu.saved);
        place(d, d.gpu, menu.saved);
    }
    catch (...)
    {
        d.gpu.disconnect();
        d.gpu = Gpu{};
        bool surround = menu.saved.surround;
        menu.saved = Presentation{};
        menu.saved.surround = surround;
        prepare(d.gpu, menu.saved);
        place(d, d.gpu, menu.saved);
    }
    menu.draft = menu.saved;
    auto screen =
        Screen::forMonitor(menu.saved.classic ? 800 : d.gpu.clientW, menu.saved.classic ? 600 : d.gpu.clientH, 600);
    d.w = screen.w;
}
