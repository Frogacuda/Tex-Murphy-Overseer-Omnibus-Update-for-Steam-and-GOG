// Match the active, busy and paused gates in MotionWindow::Poll.
bool controlKey(UINT, WPARAM, LPARAM, Display &);
bool motionEnabled()
{
    P root = gameAbi::slot(gameSlot::rootView);
    return root && *game<unsigned char *>(0x569630) && !at<int>(root, 0x80) &&
           !*game<unsigned char *>(0x567735);
}

extern "C" BOOL WINAPI Confine(const RECT *);
extern "C" void __cdecl MIDIWindowActive(int active);
// WM_ACTIVATEAPP can arrive inside Present or a display-mode change. The
// window manager owns pointer capture, but DXGI owns the presentation surface.
extern "C" void __cdecl WindowActive()
try
{
    auto d = display.get();
    if (!d || !d->window)
        return;
    bool active = *game<int *>(0x564efc) != 0;
    if (d->inactive == active)
    {
        window_clock::focus(active);
        // Keep the script clock on the same timeline as the window timers.
        // Retain its sub-tick phase while the game is in the background.
        if (active)
            at<DWORD>(game<P>(gameSlot::profile),0x2002)=GetTickCount();
        else
            ScriptClock(game<P>(gameSlot::profile));
    }
    if (active && d->inactive) d->restoreExclusive = true;
    d->inactive = !active;
    if (!active) d->wheelDegrees = 0;
    if (d->busy || d->changingFocus || active == d->focusApplied)
        return;
    P manager = gameAbi::slot(gameSlot::windows);
    if (!manager || !gameView::windows(manager).root || !gameView::windows(manager).cursor)
        return;
    d->changingFocus = true;
    d->focusApplied = active;
    MIDIWindowActive(active);
    P mixer = gameAbi::slot(gameSlot::mixer);
    if (!active)
    {
        if (*game<unsigned char *>(0x569630))
            game<void(__fastcall *)(P)>(gameEntry::storeResumeSlot)(game<P>(gameSlot::profile));
        if (mixer)
            game<int(__fastcall *)(P)>(0x4f2a1c)(mixer);
        game<gameAbi::Method<void>>(0x4c83f8)(manager);
    }
    else
    {
        if (mixer)
            game<int(__fastcall *)(P)>(0x4f29c4)(mixer);
        game<gameAbi::Method<void>>(0x4c84da)(manager);
    }
    if (display.get() == d)
    {
        if (d->wantsClip())
        {
            if (!active)
                ClipCursor(nullptr);
            else if (GetForegroundWindow() == d->window)
                d->applyClip();
        }
        d->changingFocus = false;
        d->last = 0;
    }
}
OV_FAILURE_VOID
void rawLook(const RAWMOUSE &mouse, Display &d);
void registerMouse(HWND target)
{
    RAWINPUTDEVICE mouse{1,2,target ? 0u : DWORD(RIDEV_REMOVE),target};
    if (!RegisterRawInputDevices(&mouse,1,sizeof mouse))
        diagnostics::log("Raw Input registration failed %lu",GetLastError());
}
constexpr UINT_PTR refresh = 0x114d;
LRESULT CALLBACK route(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
try
{
    auto d = display.get();
    if (!d || hwnd != d->window)
        return DefWindowProcW(hwnd, msg, wp, lp);
    auto original = d->original;
    if (msg == WM_INPUT)
    {
        RAWINPUT input{};
        UINT size=sizeof input;
        if (GET_RAWINPUT_CODE_WPARAM(wp)==RIM_INPUT &&
            GetRawInputData(reinterpret_cast<HRAWINPUT>(lp),RID_INPUT,&input,&size,sizeof(RAWINPUTHEADER))!=UINT(-1)
            && input.header.dwType==RIM_TYPEMOUSE)
            rawLook(input.data.mouse,*d);
        return DefWindowProcA(hwnd,msg,wp,lp);
    }
    if (msg == WM_DPICHANGED && !d->busy && lp && (GetWindowLongPtrW(hwnd,GWL_STYLE) & WS_CAPTION))
    {
        const auto &r = *reinterpret_cast<RECT *>(lp);
        SetWindowPos(hwnd,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);
        return 0;
    }
    if (msg == WM_SETFOCUS) d->restoreExclusive = true;
    if (msg == WM_ACTIVATEAPP || msg == WM_ACTIVATE || msg == WM_KILLFOCUS || msg == WM_SETFOCUS)
        report("window message %x active %d focus %d foreground %d", msg,
               msg == WM_ACTIVATEAPP || msg == WM_ACTIVATE ? int(LOWORD(wp)) : -1, GetFocus() == hwnd,
               GetForegroundWindow() == hwnd);
    if (msg == WM_MOVE || msg == WM_DISPLAYCHANGE || msg == WM_SETFOCUS || msg == WM_SIZE)
        d->pacer = {};
    // Exclusive mode can change the client extent after DXGI activation.
    // Keep rendering and input on the same current (non-minimized) size.
    if (msg == WM_SIZE || msg == WM_SETFOCUS || msg == WM_MOVE || msg == WM_DISPLAYCHANGE)
    {
        RECT client{};
        if (!IsIconic(hwnd) && GetClientRect(hwnd, &client) && client.right > 0 && client.bottom > 0)
        {
            d->gpu.clientW = client.right;
            d->gpu.clientH = client.bottom;
            if (d->wantsClip() && GetFocus() == hwnd)
                d->applyClip();
        }
    }
    if (msg == WM_SYSCOMMAND && d->suppressIdleCommand(wp, GetForegroundWindow()))
        return 0;
    if (movieWake && msg == movieWake)
    {
        InterlockedExchange(&d->pulse.pending, 0);
        d->pump();
        return 0;
    }
    if (msg == WM_TIMER && wp == refresh)
    {
        if (d->inactive == d->focusApplied)
            WindowActive();
        if (display.get() != d || !d->window || d->changingFocus)
            return 0;
        if (d->movie.active && d->player && d->player->mode() == 0x20e)
            d->pump();
        else if (d->cursorDirty)
            d->paintUI();
        else if (!d->inFrame && GetTickCount64() - d->last >= 14)
            d->present(false);
        return 0;
    }
    if ((msg == WM_KEYDOWN || msg == WM_KILLFOCUS) && controlKey(msg,wp,lp,*d))
        return 0;
    if (msg == WM_MOUSEWHEEL && d->roomInput() && motionEnabled() && d->wheel(wp))
        return 0;
    if (msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST && msg != WM_MOUSEWHEEL && msg != WM_MOUSEHWHEEL)
    {
        auto p = d->logical({GET_X_LPARAM(lp), GET_Y_LPARAM(lp)});
        lp = MAKELPARAM(p.x, p.y);
    }
    if (msg == WM_NCDESTROY)
    {
        d->pulse.stop();
        registerMouse(nullptr);
        KillTimer(hwnd, refresh);
        SetWindowLongPtrA(hwnd, GWLP_WNDPROC, LONG_PTR(original));
        d->window = nullptr;
        // Release D3D resources while the window thread and driver are
        // still alive. Driver callbacks are unsafe during DLL teardown.
        d->gpu.disconnect();
        d->gpu = Gpu{};
    }
    auto result = CallWindowProcA(original, hwnd, msg, wp, lp);
    if (msg == WM_MOUSEMOVE && display.get() == d && !d->roomInput())
        d->paintUI(true);
    return result;
}
OV_FAILURE(DefWindowProcA(hwnd,msg,wp,lp))
void detach()
{
    if (display && display->window)
    {
        auto &d = *display;
        registerMouse(nullptr);
        KillTimer(d.window, refresh);
        if (d.original)
            SetWindowLongPtrA(d.window, GWLP_WNDPROC, LONG_PTR(d.original));
    }
    display.reset();
}
