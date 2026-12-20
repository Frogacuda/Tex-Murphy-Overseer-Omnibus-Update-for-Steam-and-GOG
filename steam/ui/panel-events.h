#pragma once
#include "window-layout.h"

#pragma pack(push, 1)
struct Quad {
    struct Point { unsigned x, y; } points[4];
    void ShiftDraw(int, int);
    void drawTranslated(int, int);
    float slope[4], intercept[4];
    int degenerate[4];
    int Contains(int, int);
    int contains(int, int);
    void rebuild();
};
struct MoveOverlay {
    char reserved[0x14];
    int x, y;
    char gap[0xe8 - 0x1c];
    int active;
    Quad* quad;
    void refreshIfActive();
    void draw();
};

struct ModalWindow {
    char reserved[0x90];
    int phase;
    void Resume(int, int);
    void resumeIfReady(int, int);
};

class PuzzleTiles : public Dialog {
    char gap[0x1b9 - 0x101];
    void* control;
    char gapToCount[0x4ec - 0x1bd];
    int remaining;
public:
    void select(int, int);
    void PaintTiles();
    void checkSelection(void**);
    void paintAndClose();
};

struct PanelEvent { char reserved[0x1c]; int id; };
struct ScorePanel {
    void Paint();
    void onEvent(PanelEvent*);
};

struct PanelSelection {
    char reserved[12];
    int visible;
    char gap[0x1c - 16];
    signed char rowIds[0xd2 - 0x1c];
    int selection, reservedD6, hoverSlot;
    void refresh(int, int);
    void hover(int, int);
    void reset();
};

struct RoomOverlay {
    char reserved[0x120];
    int active;
    void update();
    void onInput(int, int);
};

struct StatusBadge {
    void draw(int);
    void show();
};

struct Box {
    char reserved[0x119];
    int pieces[4], indices[4];
    char gap139[16];
    int Add(int);
    Rect regions[4], layout[4];
    int active, labelVisible, mode, originX, originY;
    unsigned ticks;
    void* label;
    int count;
    int Find(int, int);
    void choose(int);
    void press(int, int);
};
static_assert(sizeof(Box) == 0x1e9);

struct OwnerControl {
    char reserved[0x88];
    int state;
    void draw(char);
    void update(int);
};

struct ToggleBoard {
    char reserved[0x4ed];
    int toggled;
    void refresh(int);
    void onCommand(int);
};

struct MovieDevice {
    char reserved[0x14];
    int kind;
    int close(int);
};
#pragma pack(pop)

extern "C" {
    void refreshOverlay();
    int closeMovieDevice(int);
    void constructRegions();
    void registerRegions();
    void constructState();
    void registerState();
}
