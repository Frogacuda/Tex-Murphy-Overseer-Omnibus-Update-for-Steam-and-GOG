#include "control-layout.h"

int Button::Type()
{
    return 0x4;
}

char Button::GetFocusCaptured()
{
    return focusCaptured;
}

char Button::GetDepressed()
{
    return depressed;
}

void Button::SetShadow(char value)
{
    shadow = value;
}

unsigned char Button::AnimDnUp()
{
    return animateDownUp;
}

void Button::AnimDnUp(unsigned char value)
{
    animateDownUp = value;
}

unsigned char Button::MouseMoveDraw()
{
    return drawOnMove;
}

void Button::MouseMoveDraw(unsigned char value)
{
    drawOnMove = value;
}

void Button::SetHelpPos(char value)
{
    helpPosition = value;
}

int Button::NumFrames()
{
    return frames;
}

void Button::SetNumFrames(int value)
{
    frames = value;
}

int Button::FrameDelay()
{
    return delay;
}

void Button::SetFrameDelay(int value)
{
    delay = value;
}

int Checkbox::Type()
{
    return 0x20;
}

int Checkbox::GetCheck()
{
    return checked;
}

char Checkbox::GetValue()
{
    return static_cast<char>(checked);
}

void Checkbox::SetAppearance(Canvas* value)
{
    appearance = value;
}

int ComboBox::Type()
{
    return 0x200;
}

ListBox* ComboBox::GetListBox()
{
    return list;
}

void ComboBox::OnLBUp(int, int) {}

void ComboBox::OnMouseMove(int, int) {}

int Entry::Type()
{
    return 0x8;
}

int Frame::Type()
{
    return 0x400;
}

int HScroll::Type()
{
    return 0x80;
}

int HScroll::GetPos()
{
    return position;
}

int MsgBox::Type()
{
    return 0x1000;
}

void MsgBox::SetTimeOut(int value)
{
    timeout = value;
}

int Radio::Type()
{
    return 0x10;
}

int Radio::GetState()
{
    return state;
}

int StaticText::Type()
{
    return 0x800;
}

void StaticText::ParseAmpersand(int value)
{
    parseAmpersand = value;
}

int Dialog::Type()
{
    return 2;
}

int Entry::WantFocus()
{
    constexpr unsigned readOnlyOrDisabled = 0x200000 | 8;
    return (style & readOnlyOrDisabled) == 0;
}

void Entry::SetReadOnly()
{
    style |= 0x200000;
}

void Entry::ClearReadOnly()
{
    style &= ~0x200000UL;
}

void Entry::SetAlphaOnly()
{
    style |= 0x20000;
}

void Entry::SetNumOnly()
{
    style |= 0x40000;
}

void Button::SetRepeat(int enabled, int interval)
{
    repeat = static_cast<char>(enabled);
    repeatInterval = interval;
}

void Button::SetSelfSave() { selfSave = 1; }
void Button::SetReadOnly() { readOnly = 1; }
// This is a one-way style switch even when called with a zero argument.
void Button::SetDepressNotify(int) { style |= 0x1000; }
void StaticText::NoRestore() { noRestore = 1; }
void MsgBox::NoRestore() { restore = 0; }

void Entry::LimitEntry(int length)
{
    if (length < 256)
        limit = length;
}

void Entry::FlushCursorLeft() { cursor = 0; }

void Entry::SetReadWrite() { ClearReadOnly(); }
char Radio::GetValue() { return static_cast<char>(GetState()); }
void Checkbox::SetReadOnly() { Disable(); }
void Radio::SetReadOnly() { Disable(); }
void Dialog::SetOpaque() { if (!IsVisible()) transparent = 0; }
void Dialog::SetTransparent() { if (!IsVisible()) transparent = 1; }
