#include "input-drain.h"
// Two legacy event paths use each range. Preserve their original inclusive
// upper bounds so wheel and extended button messages stay in the queue.
extern "C" void drainKeyboardMessages(unsigned window)
{
    QueuedMessage message;
    while (peekInput(&message, window, 0x100, 0x108, 1)) {}
}

extern "C" void drainMouseMessages(unsigned window)
{
    QueuedMessage message;
    while (peekInput(&message, window, 0x200, 0x209, 1)) {}
}

extern "C" void dispatchSongEvents();
extern "C" int pumpOnce();

// A limit of zero still polls once. Negative limits drain the queue.
extern "C" int drainGameplayInput(int limit)
{
    dispatchSongEvents();
    while (pumpOnce()) {
        if (!limit) break;
        if (limit > 0) --limit;
    }
    return 0;
}
