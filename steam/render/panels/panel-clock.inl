// The recovered panel loops set a 10 ms deadline before each step.
// Both use this monotonic clock and wait without spinning the game thread.
extern "C" DWORD WINAPI PanelClock()
try
{
    using namespace std::chrono;
    return DWORD(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}
OV_FAILURE(GetTickCount())
extern "C" DWORD WINAPI PanelWait(DWORD deadline)
try
{
    DWORD now = PanelClock();
    LONG delay = LONG(deadline - now);
    if (delay <= 0)
        return now;
    struct Timer
    {
        HANDLE handle = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                               TIMER_MODIFY_STATE | SYNCHRONIZE);
        ~Timer()
        {
            if (handle)
                CloseHandle(handle);
        }
    };
    static Timer timer;
    LARGE_INTEGER due{};
    due.QuadPart = -10000LL * delay;
    if (timer.handle && SetWaitableTimer(timer.handle, &due, 0, nullptr, nullptr, FALSE))
        WaitForSingleObject(timer.handle, delay + 10);
    else
        Sleep(delay);
    return PanelClock();
}
OV_FAILURE(GetTickCount())
