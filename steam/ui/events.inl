#include "drawing.h"

void Window::MoveTo(Canvas* canvas, int x, int y)
{
    canvas->penX = x;
    canvas->penY = y;
}

void Window::Fill(Canvas* canvas, int color) { canvas->fill = color; }
int Window::AltIsDown() { return altDown; }
int Window::IsVisible() { return rootWindow; }
void Window::SetControlColors(ControlColor value) { controlColors = value; }
void Window::SetOwnerDraw() { style |= 0x200; }
void Window::SetDblClick() { style |= 0x800; }

// Default handlers occupy real slots in the Window dispatch table.
void Window::OnKeyDown(int) {}
void Window::OnCancel() {}
void Window::OnOK() {}
void Window::Paint() {}
void Window::OnNetworkReceive(void*, unsigned long) {}

int Window::OnHitTest(int x, int y)
{
    return !(style & 0x82) && x >= bounds.left && x <= bounds.right &&
           y >= bounds.top && y <= bounds.bottom;
}

char Window::GetHotKey()
{
    for (const char* p = text; p && *p; ++p)
        if (*p == '&') return char(p[1] | 0x20);
    return 0;
}

void Window::MakeUnhidden()
{
    if (!(style & 2)) return;
    style &= ~2UL;
    for (Window* child = firstChild; child; child = child->nextSibling)
        child->style &= ~2UL;
}

// Called on the departing child. Leave its parent pointer intact for teardown.
void Window::RemoveChild(Window* child)
{
    if (parent) {
        if (prevSibling) prevSibling->nextSibling = nextSibling;
        if (nextSibling) nextSibling->prevSibling = prevSibling;
        if (parent->firstChild == child) parent->firstChild = nextSibling;
        if (parent->lastChild == child) parent->lastChild = prevSibling;
    }
    nextSibling = prevSibling = nullptr;
}

AAFont* WinMan::GetDlgFont() { return dialogFont; }
void WinMan::Quit() { quit = 1; }

Window* WinMan::SetFocusCapture(Window* value, int exclude)
{
    Window* previous = focusCapture;
    focusCapture = value;
    captureChildExclude = exclude;
    return previous;
}

void WinMan::ReleaseFocusCapture(Window* value)
{
    focusCapture = value;
    captureChildExclude = 0;
}

Window* WinMan::SetNetFocus(Window* value)
{
    Window* previous = netFocus;
    netFocus = value;
    return previous;
}

void WinMan::ReleaseNetFocus(Window* expected, Window* value)
{
    if (netFocus == expected) netFocus = value;
}

Canvas* WinMan::LoadMouseCursor(int) { return nullptr; }
void WinMan::SetDlgTexture(Canvas* value) { dialogTexture = value; }
Canvas* WinMan::GetDlgTexture() { return dialogTexture; }
void WinMan::SetCheckboxAppearance(Canvas* value) { checkboxAppearance = value; }
Canvas* WinMan::GetCheckboxAppearance() { return checkboxAppearance; }
void WinMan::SetRadioButtonAppearance(Canvas* value) { radioAppearance = value; }
Canvas* WinMan::GetRadioButtonAppearance() { return radioAppearance; }
int WinMan::GetDisplay(int mask) { return displayBits & mask; }
unsigned long WinMan::GetDisplayBits() { return displayBits; }
void WinMan::SetDisplay(int bits) { displayBits = bits; }

void Dialog::Init() {}
int Dialog::GetResult() { return result; }
void Dialog::MakeNonMoveable() { fixedPosition = 1; }
void Dialog::BorderWidth(int width) { borderWidth = width < 0 ? 0 : width; }

void Dialog::EndDialog(int value)
{
    result = value;
    completed = dismissed = 1;
}

Window* Dialog::GetDlgItem(int controlId)
{
    for (Window* child = FirstChild(); child; child = child->NextSibling())
        if (child->GetID() == controlId) return child;
    return nullptr;
}

void Dialog::Customize(Canvas* background, int frame, AAFont* typeface,
                       int a, int b, int c, int d, int e, int f)
{
    if (background) texture = background;
    border = frame;
    borderWidth = frame ? 5 : 0;
    if (typeface) font = typeface;
    // Only the middle two overrides accept zero as an explicit setting.
    if (a > 0) options[0] = a;
    if (b > 0) options[1] = b;
    if (c >= 0) options[2] = c;
    if (d >= 0) options[3] = d;
    if (e > 0) options[4] = e;
    if (f > 0) options[5] = f;
}

#pragma pack(push, 1)
class VScroll : public Window {
    Canvas *up, *track, *down, *thumb;
    Rect upFrame, downFrame;
    char reserved[12];
    int minimum, maximum, position;
    char gap[12];
    int page;
    char reservedDC[4];
    int trackFrames;
    unsigned char customGraphics;
    int thumbFrames;
    int repeating;
public:
    void OnKeyDown(int) override;
private:
    void OnLooseFocus(int) override;
    int setPosition(int);
public:
    void SetGraphics(Canvas*,int,Canvas*,int,Canvas*,int,Canvas*,int);
    int GetPos();
    int Type() override;
};

#pragma pack(pop)

int VScroll::GetPos() { return position; }
int VScroll::Type() { return 0x100; }

void Window::EnableChildHits()
{
    for (Window* child = firstChild; child; child = child->nextSibling)
        child->style &= ~0x80UL;
}

void Window::DisableChildHits()
{
    for (Window* child = firstChild; child; child = child->nextSibling)
        child->style |= 0x80;
}

void Window::SetRestore()
{
    if (!IsVisible()) restore = 1;
}

void Dialog::OnCancel() { EndDialog(2); }

// Some dialogs respond to every command from a button. Others wait for
// the click notification. The IDs 1 and 2 denote accept and cancel.
static constexpr int buttonClick = 100;

void Dialog::closeOnButton(Window* sender, int)
{
    int controlId = sender->GetID();
    if (controlId == 1 || controlId == 2) EndDialog(0);
}

void Dialog::closeOnAccept(Window* sender, int)
{
    if (sender->GetID() == 1) EndDialog(0);
}

void Dialog::closeOnAcceptClick(Window* sender, int event)
{
    if (sender->GetID() == 1 && event == buttonClick) EndDialog(0);
}

void Dialog::closeOnButtonClick(Window* sender, int event)
{
    int controlId = sender->GetID();
    if ((controlId == 1 || controlId == 2) && event == buttonClick) EndDialog(0);
}

void Dialog::returnButton(Window* sender, int)
{
    EndDialog(sender->GetID());
}

#pragma pack(push, 1)
struct CancelableDialog : Dialog {
    char reserved[0x80];
    int allowCancel;
    void cancelIfEnabled();
};
#pragma pack(pop)

void CancelableDialog::cancelIfEnabled()
{
    if (allowCancel) EndDialog(2);
}

extern "C" WinMan* windowManager;

void Window::SetParent(Window* value)
{
    parent = value ? value : windowManager->Root();
}

void Window::takeCapture(int exclude)
{
    if (windowManager->FocusCapture() == this) return;
    previousFocusCapture = windowManager->FocusCapture();
    windowManager->SetFocusCapture(this, exclude);
    if (windowManager->InFocus() != this) SetFocus();
}

void Window::dropCapture()
{
    if (windowManager->FocusCapture() != this) return;
    windowManager->SetFocusCapture(previousFocusCapture, 0);
    previousFocusCapture = nullptr;
    unknown48 = 0;
}

void Window::CaptureNet()
{
    if (windowManager->NetFocus() == this) return;
    previousNetFocus = windowManager->NetFocus();
    windowManager->SetNetFocus(this);
}

void Window::ReleaseNet()
{
    if (windowManager->NetFocus() != this) return;
    windowManager->SetNetFocus(previousNetFocus);
    // Retail clears the ordinary capture link here (see U10).
    previousFocusCapture = nullptr;
}

void Window::ResetFocus()
{
    windowManager->SetFocus(nullptr);
    if (parent) parent->OnLooseFocus(1);
}

void Dialog::Show()
{
    if (!windowManager->exiting() && !dismissed) Window::Show();
}

void Entry::OnSetFocus()
{
    anchor = length;
    caret = 0;
    repaintEntry();
    Paint();
    windowManager->SetTimer(600, 0, this);
    blinkActive = 1;
}

void Entry::OnLooseFocus(int)
{
    if (blinkActive) windowManager->KillTimer(0, this);
    caret = anchor;
    repaintEntry();
    Paint();
    blinkActive = 0;
}

void HScroll::OnLooseFocus(int)
{
    if (repeating) {
        windowManager->KillTimer(0, this);
        repeating = 0;
    }
    Paint();
}

void VScroll::OnLooseFocus(int)
{
    if (repeating) {
        windowManager->KillTimer(0, this);
        repeating = 0;
    }
    Paint();
}

void MsgBox::OnCommand(Window* sender, int command)
{
    if (command == buttonClick && sender == windowManager->InFocus())
        EndDialog(sender->GetID());
}

void MsgBox::OnTimer(int)
{
    if (--timeout != 0) return;
    EndDialog(2);
    windowManager->KillTimer(0, this);
    timeout = ~0u;
}

extern "C" void (__cdecl *windowCallback)(int);

void WinMan::RegisterFunc(void (__cdecl *callback)(int)) { windowCallback = callback; }
void WinMan::UnRegisterFunc() { windowCallback = nullptr; }

extern "C" int focusTransitionState;

void Window::OnLoseAppFocus()
{
    focusTransitionState = 0;
    for (auto child = firstChild; child; child = child->nextSibling)
        child->OnLoseAppFocus();
}

void Window::OnAcquireAppFocus()
{
    focusTransitionState = 0;
    for (auto child = firstChild; child; child = child->nextSibling)
        child->OnAcquireAppFocus();
}

void Window::AppendChild(Window* child)
{
    nextSibling = prevSibling = nullptr;
    if (!windowManager->Root()) {
        parent = nullptr;
        rootWindow = 1;
    } else if (!parent->firstChild) {
        parent->firstChild = parent->lastChild = child;
    } else {
        prevSibling = parent->lastChild;
        parent->lastChild = child;
        prevSibling->nextSibling = child;
    }
}
