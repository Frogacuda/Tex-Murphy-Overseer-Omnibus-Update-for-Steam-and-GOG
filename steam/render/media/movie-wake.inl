// The multimedia callback only queues work. Coalesce wakes if the window
// thread falls behind. The decoder refills its own queues independently.
static const UINT movieWake = RegisterWindowMessageA("Overseer.OVLive.MovieWake");
struct MovieWake
{
    HWND hwnd = nullptr;
    UINT timer = 0;
    volatile LONG pending = 0;
    static void CALLBACK wake(UINT, UINT, DWORD_PTR cookie, DWORD_PTR, DWORD_PTR)
    {
        auto self = reinterpret_cast<MovieWake *>(cookie);
        if (!InterlockedExchange(&self->pending, 1) && !PostMessageA(self->hwnd, movieWake, 0, 0))
            InterlockedExchange(&self->pending, 0);
    }
    void start(HWND window)
    {
        if (timer || !window || !movieWake)
            return;
        hwnd = window;
        if (timeBeginPeriod(1) != TIMERR_NOERROR)
            return;
        timer = timeSetEvent(2, 1, wake, reinterpret_cast<DWORD_PTR>(this),
                             TIME_PERIODIC | TIME_CALLBACK_FUNCTION | TIME_KILL_SYNCHRONOUS);
        if (!timer)
            timeEndPeriod(1);
    }
    void stop()
    {
        if (timer)
        {
            timeKillEvent(timer);
            timer = 0;
            timeEndPeriod(1);
        }
        InterlockedExchange(&pending, 0);
    }
    ~MovieWake()
    {
        stop();
    }
};
