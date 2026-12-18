#pragma pack(push, 1)
class PanelPulse : public Window {
    char reserved84[12];
    int state;
    char reserved94[0x50];
    int phase;
public:
    void startPulse();
    void stopPulse();
};

void PanelPulse::startPulse()
{
    if (state == 7) return;
    state = 7;
    phase = 2;
    windowManager->SetTimer(100, 0xa01, this);
}

void PanelPulse::stopPulse()
{
    if (state != 7) return;
    state = 5;
    phase = 0;
    windowManager->KillTimer(0xa01, this);
}

class TimedDisplay : public Window {
    char reserved84[0x48];
    unsigned char flags;
    char reservedCD[15];
    unsigned elapsed, ticks;
    __forceinline bool usesTimer() const { return (flags & 0x22) == 2; }
public:
    void restartTimer();
    void stopTimer();
    void drawFrame(Canvas*, int);
    void advance(int);
};

void TimedDisplay::restartTimer()
{
    flags |= 0x80;
    ticks = elapsed = 0;
    if (usesTimer()) windowManager->SetTimer(this, 0, 1000);
}

void TimedDisplay::stopTimer()
{
    if (usesTimer()) windowManager->KillTimer(this, 0);
}

class SecondTimer : public Window {
    int reserved84;
    unsigned char flags;
public:
    void start();
};

void SecondTimer::start()
{
    if (flags & 1) return;
    flags |= 1;
    windowManager->SetTimer(this, 0, 1000);
}

class ChildPanel : public Window {
public:
    void suspendChildren();
};

void ChildPanel::suspendChildren()
{
    windowManager->pointer()->select(5);
    for (Window* child = FirstChild(); child; child = child->NextSibling())
        child->OnLoseAppFocus();
}

class CapturedPanel : public Window {
    char reserved84[0x9c];
    int dragging;
public:
    void finishDrag();
    void rightDown(int, int);
    void rightUp(int, int);
};

void CapturedPanel::finishDrag()
{
    if (!dragging) return;
    dragging = 0;
    sceneActions->refresh();
    windowManager->pointer()->ClipToScreen();
    windowManager->pointer()->showOnce();
    dropCapture();
}

class TimedChild : public Window {
    // Both panels own the child and use the scalar deleting destructor.
protected:
    __forceinline void release(int id, int& running, Window*& child)
    {
        if (running) {
            windowManager->KillTimer(id, this);
            running = 0;
        }
        if (child) {
            delete child;
            child = nullptr;
        }
    }
};

class StripTimer : public TimedChild {
    char reserved84[0x90];
    int running;
    Window* child;
public:
    void clear();
    void finish();
};

class OverlayTimer : public TimedChild {
    char reserved84[0xa8];
    int running;
    Window* child;
public:
    void clear();
};

void StripTimer::clear() { release(20, running, child); }
void OverlayTimer::clear() { release(21, running, child); }
#pragma pack(pop)

void CapturedPanel::rightDown(int x, int y)
{
    if (!dragging) reinterpret_cast<Window*>(screenService)->OnRBDown(x, y);
}

void CapturedPanel::rightUp(int x, int y)
{
    if (!dragging) reinterpret_cast<Window*>(screenService)->OnRBUp(x, y);
}

// Let the manager hit-test children without the modal capture in the way.
// Only the panels that use the last click afterwards keep a target pointer.
class PointerPanel : public Window {
protected:
    template<bool down>
    __forceinline int dispatchClick(int x, int y, Window** last)
    {
        windowManager->SetFocusCapture(nullptr, 0);
        auto target = windowManager->InWindow(this, x, y);
        if (target && target != this) {
            if constexpr (down) target->OnLBDown(x, y);
            else target->OnLBUp(x, y);
            if (last) *last = target;
        }
        windowManager->SetFocusCapture(this, 1);
        return SetFocus();
    }
public:
    int releaseButton(int, int);
};

#pragma pack(push, 1)
class KeypadPanel : public PointerPanel {
    char reserved84[0x51c - 0x84];
    Window* last;
public:
    int pressButton(int, int);
};

class PairedButtonPanel : public PointerPanel {
    char reserved84[0x4e3 - 0x84];
    Window* last;
public:
    int pressButton(int, int);
    int releaseButton(int, int);
};
#pragma pack(pop)

int PointerPanel::releaseButton(int x, int y) { return dispatchClick<false>(x, y, nullptr); }
int KeypadPanel::pressButton(int x, int y) { return dispatchClick<true>(x, y, &last); }
int PairedButtonPanel::pressButton(int x, int y) { return dispatchClick<true>(x, y, &last); }
int PairedButtonPanel::releaseButton(int x, int y) { return dispatchClick<false>(x, y, &last); }

void TimedDisplay::advance(int)
{
    if (flags & 8) return;
    ++ticks;
    drawFrame(windowManager->Screen(), 0);
}

extern "C" void releaseStripResources();
void StripTimer::finish()
{
    releaseStripResources();
    clear();
}
