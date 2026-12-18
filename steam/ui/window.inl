#include "window-layout.h"

int Window::Right()
{
    return bounds.Right();
}

int Window::Left()
{
    return bounds.Left();
}

int Window::Top()
{
    return bounds.Top();
}

int Window::Bottom()
{
    return bounds.Bottom();
}

void Window::SetID(int value)
{
    id = value;
}

unsigned long Window::GetStyle()
{
    return style;
}

void Window::SetStyle(unsigned long value)
{
    style = value;
}

const char* Window::GetText()
{
    return text;
}

int Window::WantFocus()
{
    return 1;
}

void Window::OnKeyUp(int)
{
}

void Window::WindowRect(Rect value)
{
    bounds = value;
}

void Window::ParentSized(int, int)
{
}

int Window::IsHidden()
{
    return (style & 0x2) ? 1 : 0;
}

int Window::IsOwnerDraw()
{
    return (style & 0x200) ? 1 : 0;
}

int Window::WantDblClick()
{
    return (style & 0x800) ? 1 : 0;
}

int Window::WantEnterKey()
{
    return (style & 0x2000) ? 1 : 0;
}

int WinMan::UserExitKey() { return userExitKey; }
void WinMan::SetCaptionFont(AAFont* value) { captionFont = value; }
AAFont* WinMan::GetCaptionFont() { return captionFont; }
void WinMan::DontQuit() { quit = 0; }
void WinMan::SetCaptureChildExclude(int value) { captureChildExclude = value; }

void WinMan::UserExit()
{
    userExitKey = 1;
    quit = 1;
}

void WinMan::CancelUserExit()
{
    userExitKey = 0;
    quit = 0;
}

Window* WinMan::KeyboardFocus()
{
    if (keyboardFocus) {
        return keyboardFocus;
    }
    return InFocus();
}

void WinMan::ClearKeyboardFocus()
{
    SetKeyboardFocus(0);
}

void WinMan::Monkey(int value) { monkey = value; }
int WinMan::Monkey() { return monkey; }
void WinMan::RegisterTaskSwitchFunc(int (__cdecl *value)()) { taskSwitchFunc = value; }

void Window::OnHotKey() {}
void Window::OnLBDown(int, int) {}
void Window::OnLBUp(int, int) {}
void Window::OnLBDblClick(int, int) {}
void Window::OnRBDown(int, int) {}
void Window::OnRBUp(int, int) {}
void Window::OnRBDblClick(int, int) {}
void Window::OnMBDown(int, int) {}
void Window::OnMBUp(int, int) {}
void Window::OnMBDblClick(int, int) {}
void Window::OnMouseMove(int, int) {}
void Window::OnSetFocus() {}
void Window::OnLooseFocus(int) {}
void Window::OnOwnerDraw(odstruct*) {}
void Window::OnTimer(int) {}
void Window::SetEnterKeyToDefault() {}
void Window::ClearEnterKeyDefault() {}
void Window::SetDefault(int) {}
int Window::Type() { return 1; }
int Window::GetRestore() { return restore; }
ControlColor Window::GetControlColors() { return controlColors; }

#include "controls.inl"
#include "list.inl"
#include "rect.inl"

#include "events.inl"
#include "messages.inl"
