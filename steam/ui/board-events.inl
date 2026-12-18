#include "board-events.h"

#pragma pack(push, 1)
struct BoardControls {
    unsigned char reserved[0x514];
    Window* first;
    Window* second;
    unsigned char gap[7];
    Window* third;
    void prepare();
};
struct BoardState {
    unsigned char reserved[0x11fd];
    unsigned char shown;
};
struct ClipPair {
    unsigned char reserved[0x4e8];
    PuzzleClip *first, *second;
};
struct DragState {
    unsigned char reserved[0x544];
    int dragging;
};
#pragma pack(pop)

void BoardControls::prepare()
{
    reinterpret_cast<FocusPanel*>(this)->setup();
    auto dialog = reinterpret_cast<DialogAction*>(this);
    first = dialog->find(0x7fc);
    reinterpret_cast<FocusPanel*>(first)->ownerDraw();
    first->SetRestore();
    second = dialog->find(0x801);
    reinterpret_cast<FocusPanel*>(second)->ownerDraw();
    second->SetRestore();
    third = dialog->find(0x82c);
    reinterpret_cast<FocusPanel*>(third)->ownerDraw();
    third->SetRestore();
}

void PuzzleDialog::showBoard()
{
    auto& shown = reinterpret_cast<BoardState*>(this)->shown;
    reinterpret_cast<BoardScale*>(this)->initializeBoard();
    windowManager->pointer()->hideOnce(1);
    if (!(shown & 1)) {
        Show();
        speech(96, 3, 1);
        shown |= 1;
    }
    windowManager->pointer()->showOnce();
}

void PuzzleDialog::showAlternate()
{
    auto& shown = reinterpret_cast<BoardState*>(this)->shown;
    reinterpret_cast<BoardScale*>(this)->initializeBoard();
    boardReady();
    if (!(shown & 1)) {
        windowManager->pointer()->hideOnce(1);
        Show();
        speech(96, 14, 1);
        windowManager->pointer()->showOnce();
        shown |= 1;
    }
}

void PuzzleDialog::endDrag(int, int)
{
    finishDrag();
    windowManager->pointer()->showOnce();
    windowManager->pointer()->ClipToScreen();
    reinterpret_cast<DragState*>(this)->dragging = 0;
    if (boardReady()) EndDialog(0);
}

void PuzzleDialog::runMarkers()
{
    DoModal();
    finishLarge();
    if (scriptBytes[0] != 3)
        scriptBytes[0] = static_cast<unsigned char>(reinterpret_cast<MarkerBoard*>(this)->State());
}

void PuzzleDialog::exchangeItems()
{
    if (!(scriptBytes[0] & 1)) return;
    switch (reinterpret_cast<TimedPuzzleState*>(this)->flags) {
    case 0:
        playerStorage.changeItem(68, 2);
        playerStorage.changeItem(161, 1);
        break;
    case 1:
        playerStorage.changeItem(242, 2);
        playerStorage.changeItem(74, 1);
        break;
    }
}

void PuzzleDialog::tickClips(int id)
{
    tick(id);
    if (id) return;
    auto* clips = reinterpret_cast<ClipPair*>(this);
    if (clips->first && !clips->first->update(0)) EndDialog(0);
    if (clips->second) clips->second->update(0);
}

int SelectionDialog::run(int a, int b, int selectionMode)
{
    mode = selectionMode;
    windowManager->selectStripCursor(5);
    first = a;
    second = b;
    prepare();
    reinterpret_cast<Dialog*>(this)->DoModal();
    return result;
}

void SelectionDialog::choose(int index)
{
    result = index < 0 ? -1 : items[index];
    complete = 1;
    commit();
    reinterpret_cast<Dialog*>(this)->EndDialog(result);
}
