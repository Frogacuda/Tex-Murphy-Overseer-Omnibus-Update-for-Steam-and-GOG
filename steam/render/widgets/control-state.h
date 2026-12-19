#pragma once
namespace controlPaint {
struct ControlState {
    bool disabled, focused;
    bool active() const { return focused && !disabled; }
    int flags() const { return (disabled ? 4 : 0) | (focused ? 16 : 0); }
    int radioFrame(int checked, bool pressed) const {
        return checked | (pressed ? 2 : 0) | (active() ? 4 : 0);
    }
};
}
