#pragma once

#pragma pack(push, 1)
struct PulseTarget {
    char reserved[0x90];
    int state;
    void prepare();
};

struct ItemSelection {
    char reserved[0xd2];
    int selected;
    int hit(int, int);
    int selectAt(int, int);
};

struct LabelEvent;
struct ChapterEvent { void draw(LabelEvent*); };

struct InputWindow {
    void forward(int, int);
    void Handle(int, int);
};

struct ScenePointTable {
    void* entries;
    void apply(unsigned);
};

struct PackReader {
    void* open(void*, int);
    void closeStream(int);
    int extract(void*, char*, unsigned char**);
    int locate(void*, char*);
};
struct ArchivePath { void* openReadOnly(); };
struct RecordBuffer {
    void* memory;
    int index, count;
    RecordBuffer* initialize();
};
#pragma pack(pop)

extern "C" {
    extern PackReader* packReader;
    extern PanelLabel chapterLabel;
    void* allocateRecord(unsigned);
}

struct ProgressGauge { void advance(unsigned); };
extern "C" ProgressGauge* sceneGauge;
