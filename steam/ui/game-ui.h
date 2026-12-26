#pragma once

// The host holds borrowed byte records. Only this bridge casts them to
// the game's C++ classes, keeping both their signatures and virtual slots.
namespace gameUI {
using Record = unsigned char *;
struct Milliseconds { int value; };
int startTimer(Record manager, Record owner, int id, Milliseconds interval);
void stopTimer(Record manager, Record owner, int id);
void pauseTimer(Record manager, Record owner, int id);
void pauseAll(Record manager);
void resumeAll(Record manager);

Record setFocusCapture(Record manager, Record owner, int excludeChildren);
void dropCapture(Record window);
void setRestore(Record window);
void setOwnerDraw(Record window);
void enableWindow(Record window);
void disableWindow(Record window);
int isVisible(Record window);
Record dialogItem(Record dialog, int id);
void endDialog(Record dialog, int result);
void rotatePiece(Record image, Record scratch, int turns, int sign);
void appendPiece(Record board, Record piece);
void unlinkPiece(Record board, Record piece);
int rowCount(Record list);
int rowData(Record list, int index);
void sortRows(Record list);
char *getString(Record resources, int id, char *out, int capacity);
inline char *getString(Record resources, int id, Record out, int capacity) {
    return getString(resources,id,reinterpret_cast<char *>(out),capacity);
}
}
