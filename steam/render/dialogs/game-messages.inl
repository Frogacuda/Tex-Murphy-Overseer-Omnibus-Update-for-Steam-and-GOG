// The display subclass has already transformed pointer coordinates and
// handled raw input, presentation timers and exclusive mode transitions.
extern "C" LRESULT CALLBACK GameWindowMessage(HWND window, UINT message, WPARAM w, LPARAM l)
try
{
    auto &active = *game<int *>(0x564efc);
    auto forward = [&]() {
        if (P manager = puzzle::manager())
            views::invoke(0x4c6ed9, manager, message, w, l);
    };
    switch (message) {
    case WM_CREATE: return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_CLOSE: case WM_QUIT:
        game<void(__cdecl *)()>(0x462eea)();
        return 0;
    case WM_ACTIVATEAPP:
        active = w != 0;
        WindowActive();
        return 0;
    case WM_POWERBROADCAST:
        if (w == PBT_APMSUSPEND || w == PBT_APMRESUMEAUTOMATIC ||
            w == PBT_APMRESUMESUSPEND || w == PBT_APMRESUMECRITICAL) {
            active = w != PBT_APMSUSPEND && GetForegroundWindow() == window;
            WindowActive();
        }
        return TRUE;
    case WM_ERASEBKGND: case WM_SETCURSOR: return TRUE;
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        BeginPaint(window, &paint);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_SYSCOMMAND:
        if (w != SC_KEYMENU) break;
        forward();
        return 0;
    case WM_KEYDOWN: case WM_KEYUP: case WM_CHAR: case WM_SYSKEYDOWN: case WM_SYSKEYUP:
    case WM_TIMER: case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
        if (active) forward();
        return 0;
    case WM_PALETTECHANGED: case 0x333: case MM_MCINOTIFY:
        return 0;
    }
    return DefWindowProcA(window, message, w, l);
}
OV_FAILURE(0)
