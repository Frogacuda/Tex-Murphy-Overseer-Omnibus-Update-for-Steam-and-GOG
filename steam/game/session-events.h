#pragma once
struct StripDrag {
    unsigned reserved[0x130/4];
    int dragging;
    void draw();
    void finish();
};
struct RoomEntry {
    void enter(int, int, int);
    void mark();
};
struct MessageHost {
    void message(const char*, const char*, int);
};
#pragma pack(push, 1)
struct FocusPanel {
    unsigned char reserved[0x1bd];
    FocusPanel* child;
    void setup();
    void ownerDraw();
    int activate();
    int activateSelf();
};
#pragma pack(pop)
extern "C" {
    void endStripDrag();
    void releaseMidiDrivers();
    extern RoomEntry* roomEntry;
    extern char promptTitle[], promptText[];
}
