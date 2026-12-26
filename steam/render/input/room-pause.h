#pragma once

namespace controls {
// Save names, menu shortcuts and room navigation share the keyboard.
// A key held when a dialog closes belongs to the dialog until released.
struct RoomPause {
    unsigned depth=0;
    bool blocked[256]{};
    bool resume=false;
    unsigned traceUntil=0;

    void enter() { ++depth; }
    template<class Read>
    void leave(Read read) {
        if (--depth) return;
        for (int key=1; key<256; ++key)
            blocked[key]=(read(key)&0x8000)!=0;
        resume=true;
    }
    bool held(unsigned key, int state) {
        if (!key || key>=256 || depth) return false;
        // The low bit also reports old presses since the last poll.
        if (!(state&0x8000)) { blocked[key]=false; return false; }
        return !blocked[key];
    }
    void keyDown(unsigned key, bool repeated) {
        if (!depth && !repeated && key<256) blocked[key]=false;
    }
    template<class Time>
    void restart(Time now, Time &last, Time &elapsed) {
        if (!resume || depth) return;
        // The room consumes the previous interval before sampling the next.
        last=now;
        elapsed=0;
        resume=false;
    }
};
}
