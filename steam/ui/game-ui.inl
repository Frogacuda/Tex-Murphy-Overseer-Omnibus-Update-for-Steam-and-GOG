#include "game-ui.h"

namespace gameUI {
static WinMan *manager(Record p) { return reinterpret_cast<WinMan *>(p); }
static Window *window(Record p) { return reinterpret_cast<Window *>(p); }
static Dialog *dialog(Record p) { return reinterpret_cast<Dialog *>(p); }
static ListBox *list(Record p) { return reinterpret_cast<ListBox *>(p); }

// Both WinMan overloads remain available to legacy dispatch. New calls
// always put the owner first and distinguish the period from the ID.
int startTimer(Record p, Record owner, int id, Milliseconds interval) {
    return manager(p)->SetTimer(window(owner),id,interval.value);
}
void stopTimer(Record p, Record owner, int id) { manager(p)->KillTimer(window(owner),id); }
void pauseTimer(Record p, Record owner, int id) { manager(p)->PauseTimer(window(owner),id); }
void pauseAll(Record p) { manager(p)->PauseTimers(nullptr,-1); }
void resumeAll(Record p) { manager(p)->UnpauseTimers(nullptr,-1); }
Record setFocusCapture(Record p, Record owner, int excludeChildren) {
    return reinterpret_cast<Record>(manager(p)->SetFocusCapture(window(owner),excludeChildren));
}
void dropCapture(Record p) { window(p)->dropCapture(); }
void setRestore(Record p) { window(p)->SetRestore(); }
void setOwnerDraw(Record p) { window(p)->SetOwnerDraw(); }
void enableWindow(Record p) { window(p)->Enable(); }
void disableWindow(Record p) { window(p)->Disable(); }
int isVisible(Record p) { return window(p)->IsVisible(); }
Record dialogItem(Record p, int id) { return reinterpret_cast<Record>(dialog(p)->GetDlgItem(id)); }
void endDialog(Record p, int result) { dialog(p)->EndDialog(result); }
void rotatePiece(Record image, Record scratch, int turns, int sign) {
    auto *source=reinterpret_cast<RasterSurface *>(image);
    auto *buffer=reinterpret_cast<RasterSurface *>(scratch);
    if (buffer->width * buffer->height < source->width * source->height)
        buffer->resize(source->width,source->height);
    for (int i=0; i<turns; ++i) source->rotateWith(buffer,sign);
}
void appendPiece(Record board, Record piece) {
    reinterpret_cast<PuzzleChain *>(board)->append(reinterpret_cast<PuzzlePiece *>(piece));
}
void unlinkPiece(Record board, Record piece) {
    reinterpret_cast<PuzzleChain *>(board)->unlink(reinterpret_cast<PuzzlePiece *>(piece));
}
int rowCount(Record p) { return list(p)->GetCount(); }
int rowData(Record p, int index) { return list(p)->GetItemData(index); }
void sortRows(Record p) { list(p)->Sort(); }
char *getString(Record p, int id, char *out, int capacity) {
    return reinterpret_cast<Resource32 *>(p)->GetString(id,out,capacity);
}
}
