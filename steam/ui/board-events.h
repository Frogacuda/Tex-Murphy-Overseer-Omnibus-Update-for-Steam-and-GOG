#pragma once
struct PuzzleClip { int update(int); };

#pragma pack(push, 1)
struct SelectionDialog {
    unsigned char reserved[0x111];
    int complete, result, items[4];
    unsigned char layout[0x1d1 - 0x129];
    int mode, first, second;
    void prepare();
    void commit();
    int run(int, int, int);
    void choose(int);
};
static_assert(sizeof(SelectionDialog) == 0x1dd);
#pragma pack(pop)
