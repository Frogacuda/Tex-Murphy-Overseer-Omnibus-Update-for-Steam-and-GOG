#ifndef OVERSEER_WINDOW_LAYOUT_H
#define OVERSEER_WINDOW_LAYOUT_H

// Only pointers cross the adapter here. The legacy display implementation is gone.
class DDVideo;

class Rect {
public:
    int left;
    int top;
    int right;
    int bottom;

    Rect() { left = top = right = bottom = 0; }

    Rect(int x1, int y1, int x2, int y2, int normalize);
    Rect Intersect(Rect area);

    int Left() { return left; }
    int Top() { return top; }
    int Right() { return right; }
    int Bottom() { return bottom; }
};

class Canvas;
struct SHADE_STR;
struct odstruct;

struct ControlColor {
    struct Color { unsigned char blue, green, red; };
    Color slots[16];
};

// Virtual declarations keep the slot order expected by callers in fixed code.
// Only methods in methods.json supply implementations to the game.
class Window {
    int rootWindow;
    int painted;
protected:
    int restore;
private:
    void* background;
    friend class ComboBox;
    friend class Button;
    __forceinline void saveBackground();
    void captureBackground();
    Rect bounds;
protected:
    __forceinline int insideBounds(int x, int y) const
    {
        return x >= bounds.left && x <= bounds.right && y >= bounds.top && y <= bounds.bottom;
    }
    __forceinline int topEdge() const { return bounds.top; }
    __forceinline int leftEdge() const { return bounds.left; }
    __forceinline int rightEdge() const { return bounds.right; }
    __forceinline Window* commandTarget() const { return parent; }
private:
    int id;
    char* text;
protected:
    unsigned long style;
private:
    Window* parent;
    Window* firstChild;
    Window* lastChild;
    Window* nextSibling;
    Window* prevSibling;
    Window* previousFocusCapture;
    int unknown48;
    Window* previousNetFocus;
protected:
    ControlColor controlColors;
private:
    int altDown;

public:
    void AppendChild(Window*);
    void ChangePosition(int, int);
    void forwardChar(int);
    void forwardKey(int);
    void forwardPress(int, int);
    void forwardRelease(int, int);
    void forwardMotion(int, int);
    void paintOnFocus();
    void paintOnBlur(int);
    void paintScrollFocus();
    void paintOnRefresh(int);
    void helpKey(int);
    void forwardOptionalKey(int);
    void buttonKey(int);
    void activateButton();
    void activateRadio();
    void ReleaseFocus();
    void CaptureFocus(int);
    void SetParent(Window*);
    void takeCapture(int);
    void dropCapture();
    void CaptureNet();
    void ReleaseNet();
    void pressOwner(int, int);
    void pressToggle(int, int);
    void releaseOwner(int, int);
    void EnableChildHits();
    void Enable();
    void Disable();
    void hideAndDisable(int);
    void enableAndRefresh(int);
    void DisableChildHits();
    void RemoveChild(Window*);
    void SetControlColors(ControlColor);
    int AltIsDown();
    int IsVisible();
    void clearPanel(Window*);
    void NextFocus();
    void PrevFocus();
    int withinCapture(Window*);
    void placePanel(unsigned, unsigned, unsigned, unsigned);
private:
    __forceinline bool acceptFocus();
public:
    void SetOwnerDraw();
    void SetDblClick();
    void Refresh();
    void SetShadeRectColors(SHADE_STR* const);
    void SetColor(Canvas*, unsigned long);
    void SetInk(Canvas*, unsigned long, int);
    void LineTo(Canvas*, int, int);
    void DrawRect(Canvas*, Rect);
    void DrawTextA(Canvas*, char*);
    void Blit(Canvas*, int, int, Canvas*);
    void StretchBlit(Canvas*, Rect, Canvas*, Rect);
    Canvas* CreateCanvas(int, int);
    void DestroyCanvas(Canvas*);
    void MoveTo(Canvas*, int, int);
    void Fill(Canvas*, int);
    int Width();
    int Height();
    int Right();
    int Left();
    int Top();
    int Bottom();
    __declspec(dllexport) int GetID() { return id; }
    void SetID(int value);
    unsigned long GetStyle();
    void SetStyle(unsigned long value);
    __declspec(dllexport) Window* Parent() { return parent; }
    __declspec(dllexport) Window* FirstChild() { return firstChild; }
    __declspec(dllexport) Window* LastChild() { return lastChild; }
    __declspec(dllexport) Window* NextSibling() { return nextSibling; }
    __declspec(dllexport) Window* PrevSibling() { return prevSibling; }
    __declspec(dllexport) Rect WindowRect() { return bounds; }
    int IsHidden();
    __declspec(dllexport) int IsEnabled() { return (style & 0x8) ? 0 : 1; }
    int IsOwnerDraw();
    int WantDblClick();
    int WantEnterKey();
    int GetRestore();
    void SetRestore();
    __declspec(dllexport) __forceinline ControlColor GetControlColors();
protected:
    char GetHotKey();
    void WindowRect(Rect value);
    __forceinline void showFamily(bool showChildren);
    __forceinline void setFirstDefault(int value);
    virtual void ParentSized(int width, int height);

public:
    // Declaration order follows the retail vtable beginning at RVA 0x11F000.
    virtual int WantFocus();
    virtual void OnSetText();
    virtual void OnOK();
    virtual void OnCancel();
    virtual void OnHelp();
    virtual void OnCommand(Window* control, int command);
    virtual void OnShiftChanged(int shift);
    virtual void OnSysKeyDown(int key);
    virtual void OnSysKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnKeyUp(int key);
    virtual void OnChar(int key);
    virtual void OnHotKey();
    virtual void OnLBDown(int, int);
    virtual void OnLBUp(int, int);
    virtual void OnLBDblClick(int, int);
    virtual void OnRBDown(int, int);
    virtual void OnRBUp(int, int);
    virtual void OnRBDblClick(int, int);
    virtual void OnMBDown(int, int);
    virtual void OnMBUp(int, int);
    virtual void OnMBDblClick(int, int);
    virtual void OnMouseMove(int, int);
    virtual int OnHitTest(int x, int y);
    virtual void OnSetFocus();
    virtual void OnLooseFocus(int);
    virtual void OnEnable();
    virtual void OnDisable();
    virtual void OnRefresh(int redraw);
    virtual void OnLoseAppFocus();
    virtual void OnAcquireAppFocus();
    virtual void OnOwnerDraw(odstruct*);
    virtual void OnTimer(int);
    virtual void OnNetworkReceive(void* data, unsigned long size);
    virtual void SetEnterKeyToDefault();
    virtual void ClearEnterKeyDefault();
    virtual void SetDefault(int);
    virtual int Type();
    virtual ~Window();
    virtual void CloseWindow();
    virtual void Show();
    virtual void Hide(int value);
    virtual int SetFocus();
    virtual void ResetFocus();
    virtual void Paint();
    virtual void ClearWindow();
    virtual void Move(int x, int y);
    virtual void Size(int width, int height, int redraw);
    virtual void Center();
    virtual void SetText(char* label, int takeOwnership);
    virtual const char* GetText();
    virtual void ShowHidden();
    virtual void MakeHidden();
    virtual void MakeUnhidden();
};

class AAFont;
class CursorPresentation;
class MouseCursor;

class WindowTimers;

class WinMan {
    int quit;
    Window* root;
    Window* focus;
    Window* netFocus;
    Window* focusCapture;
    Window* keyboardFocus;
    int captureChildExclude;
    Canvas* screen;
    DDVideo* ddVideo;
    unsigned char reservedSurface[0x6c];
    unsigned reservedMessageSlot;
    WindowTimers* timers;
    int userExitKey;
    int (__cdecl *taskSwitchFunc)();
    AAFont* captionFont;
    Canvas* dialogTexture;
    Canvas* checkboxAppearance;
    Canvas* radioAppearance;
    int monkey;
    AAFont* dialogFont;
    unsigned char unknownB8[0x18];
    unsigned long displayBits;
    CursorPresentation* cursor;

public:
    int LockSurface();
    void UnlockSurface();
    void StopPaint();
    AAFont* GetDlgFont();
    void Quit();
    void RegisterFunc(void (__cdecl *)(int));
    void UnRegisterFunc();
    void ClearKeyboardMessages(Window*);
    void ClearMouseMessages(Window*);
    void KillTimer(Window*, int);
    void KillTimer(int, Window*);
    void PauseTimer(Window*, int);
    void PauseTimers(Window*, int);
    Window* MouseWindow(int, int);
    void kill(Window*, int);
    Window* InWindow(int, int);
    Window* InWindow(Window*, int, int);
    void UnpauseTimer(Window*, int);
    void UnpauseTimers(Window*, int);
    int SetTimer(Window*, int, int);
    int SetTimer(int, int, Window*);
    Window* SetFocusCapture(Window*, int);
    void ReleaseFocusCapture(Window*);
    Window* SetNetFocus(Window*);
    void ReleaseNetFocus(Window*, Window*);
    Canvas* LoadMouseCursor(int);
    void SetCursor(int);
    void assignFont(AAFont*);
    void simulate();
    int Dispatch();
    void discardMouse(Window*);
    void selectStripCursor(int);
    Window* capturePanel(Window*, int);
    void SetCursor(MouseCursor*);
    void SetCursor(void*);
    void GetCursor(MouseCursor*);
    void SetDlgTexture(Canvas*);
    Canvas* GetDlgTexture();
    void SetCheckboxAppearance(Canvas*);
    Canvas* GetCheckboxAppearance();
    void SetRadioButtonAppearance(Canvas*);
    Canvas* GetRadioButtonAppearance();
    int GetDisplay(int);
    unsigned long GetDisplayBits();
    void SetDisplay(int);
    void SetCaptionFont(AAFont* value);
    AAFont* GetCaptionFont();
    void DontQuit();
    __declspec(dllexport) Window* InFocus() { return focus; }
    __declspec(dllexport) Window* FocusCapture() { return focusCapture; }
    __declspec(dllexport) void SetFocus(Window* value) { focus = value; }
    __declspec(dllexport) Window* NetFocus() { return netFocus; }
    void SetCaptureChildExclude(int value);
    __declspec(dllexport) Window* Root() { return root; }
    __declspec(dllexport) Canvas* Screen() { return screen; }
    void UserExit();
    void CancelUserExit();
    __forceinline bool exiting() const { return userExitKey != 0; }
    __forceinline CursorPresentation* pointer() const { return cursor; }
    int UserExitKey();
    __declspec(dllexport) void SetKeyboardFocus(Window* value) { keyboardFocus = value; }
    Window* KeyboardFocus();
    void DoMonkey();
    void ClearKeyboardFocus();
    void Monkey(int value);
    int Monkey();
    __declspec(dllexport) DDVideo* GetDDVideo() { return ddVideo; }
    void RegisterTaskSwitchFunc(int (__cdecl *value)());
};


#pragma pack(push, 1)
class Dialog : public Window {
    int dismissed, result;
    int reserved8c, transparent, reserved94;
    int completed;
    char reserved9c[0x10];
    Rect dragArea;
    int dragging;
    char reservedC0[0xc];
    unsigned char fixedPosition;
    int restoreCapture;
    Canvas* texture;
    int border;
    AAFont* font;
    int reservedDd;
    int options[6];
    int borderWidth;
    int reservedFd;
protected:
    virtual void Init();
    void MovePosition(Window*, int, int);
public:
    void dragBorder(Rect);
    int GetResult();
    void Show() override;
    int DoModal();
    void OnLBUp(int, int) override;
    void OnLBDown(int, int) override;
    void Paint() override;
    void Move(int, int) override;
    void OnKeyDown(int) override;
    void runModal();
    void OnCancel() override;
    void SetEnterKeyToDefault() override;
    void ClearEnterKeyDefault() override;
    void EndDialog(int);
    void closeOnButton(Window*, int);
    void closeOnAccept(Window*, int);
    void closeOnAcceptClick(Window*, int);
    void closeOnButtonClick(Window*, int);
    void returnButton(Window*, int);
    void styleList();
    void styleCombo();
    void darkenButton();
    void MakeNonMoveable();
    void SetOpaque();
    void SetTransparent();
    void BorderWidth(int);
    Window* GetDlgItem(int);
    void Customize(Canvas*, int, AAFont*, int, int, int, int, int, int);
    int Type() override;
};
#pragma pack(pop)
static_assert(sizeof(Window) == 0x84 && sizeof(Dialog) == 0x101);
#endif
