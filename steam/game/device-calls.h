#pragma once
#include "../ui/drawing.h"

extern "C" void releaseFontTables(int);
extern "C" void finishHint();

struct ClipHandle {
    unsigned reserved[0x88/4];
    int active;
    void close();
    void release();
};

struct DialogAction {
    Window* find(int);
    void cancel();
};

#pragma pack(push, 1)
struct RefreshPanel {
    unsigned char reserved[0x1a27];
    struct Child {
        struct Operations {
            void* reserved[0xb4/4];
            void (__thiscall* refresh)(Child*);
        } *operations;
    } *child;
    void paint();
    void refresh();
};

struct PaintTarget {
    void* snapshot(Rect);
    void copy(int, int, Canvas*, Rect);
};

struct RegionEvent {
    unsigned reserved[2];
    Rect region;
};

struct RegionWindow {
    unsigned char reserved[0x101];
    Canvas* source;
    PaintTarget* destination;
    void paint(RegionEvent*);
};
#pragma pack(pop)

struct HintShape { void move(int, int); };
struct HintPlacement {
    unsigned reserved[5];
    int left, top;
    unsigned reserved1c[(0xe8-0x1c)/4];
    HintShape* shape;
    void setup();
    void place();
};

struct TextWindow {
    struct Operations {
        void* reserved[0xc8/4];
        void (__thiscall* setText)(TextWindow*, char*, int);
    } *operations;
    void open(int, int, int, int, Window*, int, unsigned long);
    void openWithText(char*, int, int, int, int, Window*, int, unsigned long);
};

struct StreamSetup {
    unsigned char base[0x40dc];
    unsigned first;
    unsigned char buffer[0x2000];
    unsigned second;
    void create(int, int);
    void* initialize(int, int);
};

struct PaintManager {
    PaintTarget* start(Window*);
    void finish();
};
extern "C" void enableDrawingKey(Canvas*);
