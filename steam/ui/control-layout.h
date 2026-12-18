#pragma once
#include "window-layout.h"

class ListBox;

// Button frame and repeat fields are unaligned in the game object.
#pragma pack(push, 1)
class Button : public Window {
    void OnSetFocus() override;
    void OnLooseFocus(int) override;
    unsigned char unknown84[0xC];
    char focusCaptured;
    unsigned char unknown91, drawFlags;
    char selfSave;
    char shadow;
    unsigned char unknown95[10];
    char readOnly;
    char depressed;
    unsigned char unknownA1[6];
    char repeat;
    unsigned char unknownA8[0x18];
    int defaultButton;
    void Paint() override;
    unsigned char drawOnMove;
    unsigned char animateDownUp;
    char helpPosition;
    int frames;
    int delay;
    int frameOrder, columns, rows;
    signed char sequence[20];
    unsigned char unknownEF[16];
    int repeatInterval;
public:
    void SetDefault(int) override;
    void Draw(char);
    void centerMouse();
    void AutoChoose();
    void SetAnim(signed char*);
    void SetupGraphic(int, signed char*, int, int, int, int);
    void SetSelfSave();
    void SetReadOnly();
    void SetDepressNotify(int);
    void SetRepeat(int enabled, int interval);
    virtual int Type();
    char GetFocusCaptured();
    char GetDepressed();
    void SetShadow(char value);
    unsigned char AnimDnUp();
    void AnimDnUp(unsigned char value);
    unsigned char MouseMoveDraw();
    void MouseMoveDraw(unsigned char value);
    void SetHelpPos(char value);
    int NumFrames();
    void SetNumFrames(int value);
    int FrameDelay();
    void SetFrameDelay(int value);
};

class Checkbox : public Window {
    void Draw();
    void Paint() override;
    int checked;
    int pressed, tracking;
    void OnLBDown(int, int) override;
    void OnMouseMove(int, int) override;
    void OnHotKey() override;
    Canvas* appearance;
public:
    virtual int Type();
    void SetReadOnly();
    int GetCheck();
    void SetValue(char);
    void SetCheck(int);
    char GetValue();
    void SetAppearance(Canvas* value);
};

class ComboBox : public Window {
public:
    void Show() override;
private:
    unsigned char unknown84[0x28];
    ListBox* list;
    void DrawSelection(Canvas*);
public:
    void OnChar(int) override;
    void ShowHidden() override;
    void OnOwnerDraw(odstruct*) override;
    virtual int Type();
    __declspec(dllexport) __forceinline ListBox* GetListBox();
    int FindItem(char*);
    int FindItem(int);
    int SetItemData(int, int);
    int GetItemData(int);
    int Reset();
    int GetItem(int, char*);
    void OnSetFocus() override;
    void OnLooseFocus(int) override;
    int SetCurSel(int);
    int AddItem(char*, int);
    void RemoveItem(int);
    int GetCurSel();
    int GetCount();
    virtual void OnLBUp(int x, int y);
    virtual void OnMouseMove(int x, int y);
};

class Entry : public Window {
    int reserved;
    int limit;
    int anchor, caret;
    int cursorVisible;
    int length;
    int CharXPos(int);
    int prefixWidth(int);
    int indexAt(int);
    void DrawCursor();
    void OnLBDown(int, int) override;
    void MakeCursorVisible();
    void FlushCursorRight();
    int ClearSelection();
    void BackSpace(int);
    void SetEntry(char*, unsigned char);
    void HideCursor();
    int cursor;
    int blinkActive;
    void OnSetFocus() override;
    void OnLooseFocus(int) override;
    int captured;
    void OnLBUp(int, int) override;
public:
    void Paint() override;
    int visible();
    void LimitEntry(int);
    void clearText();
    void repaintEntry();
    void GetEntry(char*, int);
    void FlushCursorLeft();
    void SetNumOnly();
    void SetAlphaOnly();
    void SetReadWrite();
    void ClearReadOnly();
    void SetReadOnly();
    int WantFocus();
    virtual int Type();
};

class Frame : public Window {
public:
    virtual int Type();
};

class HScroll : public Window {
public:
    void SetRange(int, int, int);
private:
    unsigned char unknown84[0x10];
    int minimum, maximum, position;
    unsigned char gap[12];
    int page;
    int reservedB0;
    int repeating;
public:
    void OnKeyDown(int) override;
private:
    void OnLooseFocus(int) override;
    int setPosition(int);
public:
    virtual int Type();
    int GetPos();
};

class MsgBox : public Dialog {
    unsigned char unknown101[0x10];
    unsigned timeout;
    void OnCommand(Window*, int) override;
    void OnTimer(int) override;
public:
    virtual int Type();
    void NoRestore();
    void SetTimeOut(int value);
    int DoMessage();
    void OnKeyDown(int) override;
};

class Radio : public Window {
    void Draw();
    void Paint() override;
    int state, tracking, pressed;
    void OnLBDown(int, int) override;
    void OnMouseMove(int, int) override;
public:
    virtual int Type();
    char GetValue();
    void SetReadOnly();
    void SetValue(char);
    int GetState();
    void SetState(int);
};

class StaticText : public Window {
    int parseAmpersand;
    int noRestore;
public:
    virtual int Type();
    void NoRestore();
    void ParseAmpersand(int value);
};

#pragma pack(pop)

#pragma pack(push, 1)
struct lbstruct {
    int data;
    unsigned int flags;
    char text[1];
};

#pragma pack(pop)

class VScroll;

class ListBox : public Window {
    friend class TextListView;
    friend struct ListBorder;
    void ResizeIndex();
    void ResizeMem();
    void UpdatePaint(int, int);
    int isInView(int);
    int chooseRow(int);
    void SetScroll();
    void Select(int);
    void Deselect(int);
    void ShowCurSel();
    void ShowForCombo();
    int SetTopItem(int);
    void removeRow(int);
    void OnCommand(Window*, int) override;
    int count;
    int currentSelection;
    int topItem;
    int visibleItems;
    int itemHeight;
    int indexSize, indexIncrement;
    int memorySize, memoryIncrement, memoryUsed;
    int selectedCount;
    int* offsets;
    int sortIndex, sortLength, caseSort;
    int selectOnMouseMove, captured;
    int sortDirection;
    int repeatTimer, comboCaptured;
    int noCopyScroll;
    char* items;
    VScroll* scrollBar;
    int hideScrollBar;

    __declspec(dllexport) __forceinline lbstruct* GetItem(int index);
public:
    __declspec(dllexport) int GetTopItem() { return topItem; }
    __declspec(dllexport) int GetNumSelected() { return selectedCount; }
    __declspec(dllexport) void SetNoCopyScroll() { noCopyScroll = 1; }
    void Sort();
    int FindItemPartial(char*);
    void enableList();
    void revealList();
    int GetUsableWidth();
    __declspec(dllexport) void SetItemHeight(int height) { itemHeight = height; }
    __declspec(dllexport) int GetIndexSize() { return indexSize; }
    __declspec(dllexport) int GetMemSize() { return memorySize; }
    __declspec(dllexport) void SetIndexInc(int increment) { indexIncrement = increment; }
    __declspec(dllexport) void SetMemInc(int increment) { memoryIncrement = increment; }
    __declspec(dllexport) virtual int Type() { return 0x40; }
    __declspec(dllexport) int GetCaseSort() { return caseSort; }
    __declspec(dllexport) void SetCaseSort(int value) { caseSort = value; }
    __declspec(dllexport) int GetSortDirection() { return sortDirection; }
    __declspec(dllexport) void SetSortDirection(int value) { sortDirection = value; }
    __declspec(dllexport) int GetSortIndex() { return sortIndex; }
    __declspec(dllexport) void SetSortIndex(int value) { sortIndex = value; }
    __declspec(dllexport) void SetSortLen(int length) { sortLength = length; }

    void SetNoScroll();
    void SetMultiSel();
    __declspec(dllexport) __forceinline void SetNoSel();
    int SetCurSel(int);
    int AddItem(char*, int);
    void RemoveItem(int);
    int Reset(int);
    int GetCount();
    int GetCurSel();
    int GetItemData(int index);
    int SetItemData(int index, int data);
    int IsItemSelected(int index);
    void OnLBDblClick(int, int) override;
    int FindItem(int data);
    int FindItem(char* label);
    int GetItem(int index, char* destination);
    int GetItem(int index, char* destination, int capacity);
};

// Preserve both puzzle families' completion slots in the dialog vtable.
class PuzzleDialog : public Dialog {
    virtual void reservedE0();
    virtual void reservedE4();
    virtual void reservedE8();
    virtual void finishSmall();
    virtual void reservedF0();
    virtual void reservedF4();
    virtual int boardReady();
    virtual void reservedFC();
    virtual void finishLarge();
    virtual void finishDrag();
public:
    void runMarkers();
    void exchangeItems();
    void speech(int, int, int);
    void showBoard();
    void showAlternate();
    void tick(int);
    void tickClips(int);
    void repeatMouse(int);
    void endDrag(int, int);
    void releaseTile(int, int);
    void runClips();
    void runChoice();
    void runInventory();
    void runTimed();
    void applyFlags();
    void runCentered();
    void activateAtPointer(int);
    void playClips();
    void handleKey(int);
    void awardSmall();
    void awardLarge();
    void runSmall();
    void runLarge();
    void runScoredSmall();
    void runScoredLarge();
};

class SettingsTabs {
public:
    int hitTest(int, int);
    void draw();
};

class SaveTable {
public:
    void release(int, int);
    void drawRow(odstruct*);
};

class HelpService {
public:
    int show(Window*, int topic);
};
extern "C" HelpService* gameHelp;
extern "C" void endPanelHelp(int);

class CursorImage {
public:
    virtual void slot00();
    virtual void slot04();
    virtual void slot08();
    virtual void slot0c();
    virtual void slot10();
    virtual void slot14();
    virtual void slot18();
    virtual void slot1c();
    virtual void dispose(int);
};
class TGAImage {
    char header[24];
    void* pixels;
    CursorImage* image;
    int ownsPixels, ownsImage, flags, format;
    void LoadText(char*);
    void buildPixels(int,int);
    void buildLabel(int,int);
public:
    CursorImage* GetCanvas(int,int);
    TGAImage(CursorImage*);
    TGAImage(int);
    ~TGAImage();
    void Load(char*);
};

class MouseCursor {
    int kind, flags, reserved08;
    CursorImage* image;
    int reserved10[5], current, reserved28[2];
    unsigned long frames[65];
    int reserved134, owner;
    void load(int);
    friend class CursorPresentation;
    void copyState(const unsigned*);
public:
    MouseCursor();
    MouseCursor(int);
    MouseCursor(Canvas*, int, int, int, int, int);
    void loadFrames(Canvas*, int, int, int, int, int, unsigned);
    ~MouseCursor();
};

class CursorPresentation {
    struct Screen { int reserved[2], width, height; };
    char reserved[0x20];
    Screen* screen;
    Rect clipBounds;
    int hideLevel;
    unsigned state[12];
public:
    void advanceFrame();
    __forceinline unsigned cursorType() const { return state[0]; }
    int HideLevel();
    int ButtonDown(int, int);
    int pressed(int, int);
    void select(int);
    void select(MouseCursor*);
    void setHandle(void*);
    void position(int*, int*);
    void place(int, int);
    void hideOnce(int);
    void showOnce();
    void ClipTo(int, int, int, int);
    void ClipToScreen();
    void ResetClip();
    void Hide(int, int);
    void Show(int);
    void GetCursor(MouseCursor*);
};

class PuzzlePressDialog : public Dialog {
    unsigned char reserved101[0x4e8 - 0x101];
    int blocked;
public:
    void press(int, int);
};
