#pragma once
#include "panel-events.h"

#pragma pack(push, 1)
struct DialChoice {
    unsigned char reserved[28];
    int position;
};
struct ChoiceActions {
    char reserved[0x4db];
    DialChoice choices[3];
    unsigned char waitForSound;
    void next(DialChoice*);
    void previous(DialChoice*);
    void playSound(int, int);
    void drawChoice(unsigned);
    void drawAll();
};

struct HoverActions {
    char reserved[0x14];
    int x, y;
    char gap[0xfc - 0x1c];
    Quad *front, *back;
    void setup();
    void drawFront();
    void drawBack();
};

struct FrameActions {
    char reserved[0x2c];
    unsigned style;
    void show(char);
    void showFrame(unsigned);
};

struct ScrollActions {
    char reserved[0x84];
    unsigned count;
    int selected, first, visible;
    char gap[0xdc - 0x94];
    ScrollActions* scroll;
    void range(int, int, int);
    int position(int);
    void sync();
};

struct CameraMatrix {
    float data[16];
    void identity();
    CameraMatrix& loadIdentity();
    CameraMatrix& multiply(const CameraMatrix&);
    CameraMatrix& translate(const float*);
    CameraMatrix& rotateY(float, float);
    CameraMatrix& scale(float, float, float);
};

struct CameraTransform {
    char prefix[0x60];
    CameraMatrix world, auxiliary;
    void refresh();
    void reset(float, float, float);
    void offset(float);
};

struct IndexedColor {
    char reserved[0x90];
    unsigned color;
    unsigned char closest(int, int, int);
    unsigned* setPacked(unsigned*, unsigned);
    unsigned* setComponents(unsigned*, int, int, int);
};
#pragma pack(pop)
