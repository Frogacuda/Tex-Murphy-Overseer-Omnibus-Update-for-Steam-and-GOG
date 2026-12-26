// The outer loop drains messages, resumes pending scripts, then runs the
// room or the non-room scene. Pace once here even when nothing is drawn.
// Individual opcodes, input callbacks and movie wakes have no frame wait.
extern "C" int __cdecl GameplayPump(int limit)
try
{
    if (display) display->pacer.pace(display->window);
    return game<int(__cdecl *)(int)>(0x42ad8f)(limit);
}
OV_FAILURE(0)
static DWORD idleInterval()
{
    if (!display) return 16;
    display->pacer.ensure(display->window);
    return DWORD((display->pacer.period+999999)/1000000);
}
static void awaitInput(DWORD ms)
{
    if (ms) MsgWaitForMultipleObjectsEx(0,nullptr,ms,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
}
// The script reset transition allows two seconds for queued messages.
// Preserve the original filtered pump and wake immediately for input.
static void ResetPump(DWORD elapsed)
try
{
    if (elapsed < 2000) awaitInput(std::min(idleInterval(),2000UL-elapsed));
    game<void(__cdecl *)()>(0x42aa45)();
}
OV_FAILURE_VOID
// Dialog and panel loops drain the queue. Sleep only while it is empty,
// without delaying timers, movie wakes, paints or player input.
extern "C" int __fastcall DialogDispatch(P manager)
try
{
    if (!gameView::windows(manager).userExitKey && !at<int>(manager,0) && !at<int>(manager,0xb0))
        awaitInput(idleInterval());
    return game<gameAbi::Method<int>>(0x4c6d7e)(manager);
}
OV_FAILURE(0)
extern "C" void WINAPI PanelIdle(DWORD)
try
{
    awaitInput(idleInterval());
}
OV_FAILURE_VOID
// Mode zero deliberately suppresses all puzzle interaction. Run only
// WinMan's sprite move, never MouseWindow or the dialog hover handler.
static void moveLockedCursor(const MSG &msg)
{
    auto d = display.get();
    if (!d || msg.message != WM_MOUSEMOVE || !d->window || msg.hwnd != d->window ||
        d->inactive || d->changingFocus || d->busy || d->inFrame)
        return;
    P manager = gameAbi::slot(gameSlot::windows);
    P cursor = manager ? gameView::windows(manager).cursor : nullptr;
    if (!cursor || at<int>(cursor, 0x38) != 0x82 || at<int>(cursor, 0x34) <= 0)
        return;
    auto p = d->logical({GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam)});
    game<gameAbi::Method<void, int, int>>(0x4d3166)(cursor, p.x, p.y);
    if (display.get() == d)
        d->paintUI(true);
}
extern "C" void __cdecl WaitPuzzleInput(DWORD delay, unsigned mode)
try
{
    if (mode >= 4) return;
    const UINT *ignored = game<const UINT **>(0x53ae40)[mode];
    DWORD deadline = GetTickCount() + delay;
    for (;;) {
        LONG left = LONG(deadline - GetTickCount());
        if (left < 0) break;
        awaitInput(std::min(idleInterval(), DWORD(left) + 1));
        MSG message{};
        if (!PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) continue;
        if (message.message == WM_QUIT) {
            PostQuitMessage(int(message.wParam));
            return;
        }
        if (mode == 0) moveLockedCursor(message);
        const UINT *filter = ignored;
        while (*filter != UINT(-1) && *filter != message.message) ++filter;
        if (*filter != UINT(-1)) continue;
        TranslateMessage(&message);
        DispatchMessageA(&message);
        if (mode == 3 && message.message == WM_LBUTTONUP) break;
    }
}
OV_FAILURE_VOID
