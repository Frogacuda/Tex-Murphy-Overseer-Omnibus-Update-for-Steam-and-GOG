#pragma once

// Subsystems backed by different portions of the shared player record.
// Only the receiver address crosses these boundaries.
struct PlayerServices {
    unsigned char* block(unsigned, int, int*);
    void setHeight(short);
    void setCeiling(short);
    void setFloor(short);
    void setBase(short);
    void changeItem(int, unsigned char);
    void changeSecondary(int, unsigned char);
    void checkpoint();
    void adjustList(int, short*);
    void storeBits(int, unsigned char*);
    int saveProfile();
};

struct ChapterServices { void update(int, int, int); };
struct ItemPanelService {
    void resetSelection();
    int available(int);
};

extern "C" {
    extern PlayerServices playerServices;
    extern ItemPanelService* itemPanel;
    extern ChapterServices* chapterService;
    extern short sceneHeight;
    extern unsigned char stateFlags[], stateCodes[];
}
