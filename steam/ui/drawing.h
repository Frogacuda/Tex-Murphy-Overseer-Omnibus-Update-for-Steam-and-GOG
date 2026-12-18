#pragma once
#include "window-layout.h"

class CanvasText {
public:
    void draw(Canvas*, char*, int);
};

class Canvas {
public:
    int acquire(void*);
    void releaseSurface(void*);
    void PopState();
    struct Operations {
        void* reserved[7];
        Canvas* (__thiscall* create)(Canvas*, int, int);
        void (__thiscall* destroy)(Canvas*, int);
        void* reserved24;
        unsigned* (__thiscall* color)(Canvas*, unsigned*, unsigned, unsigned, unsigned);
        unsigned* (__thiscall* packedColor)(Canvas*, unsigned*, unsigned);
        int (__thiscall* dispatch)(Canvas*, int, int);
        void* reserved34;
        void (__thiscall* label)(Canvas*, char*, int);
    } *operations;
    int reserved04, width, height;
    char reserved[0x3c];
    int penX, penY, reserved54, fill;

    int reserved5c[2];
    class Font* bitmapFont;
    CanvasText* font;
    void DrawText(char*, int);
    void drawLabelAt(int, int, char*);
    int rasterMode(int, int);
    void lineTo(int, int);
    void rectangle(int, int, int, int);
    void drawText(char*, int);
    void blit(int, int, Canvas*);
    void stretch(int, int, int, int, Canvas*, int, int, int, int);
};
