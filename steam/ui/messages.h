#pragma once
class Window;

class WindowTimers {
public:
    void Kill(Window*, int);
    void Pause(Window*, int);
    void Unpause(Window*, int);
    void SetPaused(Window*, int, int);
    int Set(Window*, int, int);
};

extern "C" void drainKeyboardMessagesA(Window*);
extern "C" void drainMouseMessagesA(Window*);
