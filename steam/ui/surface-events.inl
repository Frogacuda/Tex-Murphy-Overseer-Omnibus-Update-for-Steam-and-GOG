int WinMan::LockSurface() { return screen->acquire(reservedSurface); }
void WinMan::UnlockSurface() { screen->releaseSurface(reservedSurface); }

void WinMan::StopPaint()
{
    screen->PopState();
    screen->releaseSurface(reservedSurface);
}

struct TimedDismissal : Dialog {
    void finish();
};

void TimedDismissal::finish()
{
    windowManager->KillTimer(31, this);
    EndDialog(-1);
}
