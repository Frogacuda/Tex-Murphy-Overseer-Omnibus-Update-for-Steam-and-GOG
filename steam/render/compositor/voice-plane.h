#pragma once
#include "../maps.h"

namespace native {
struct Rect
{
    float x, y, w, h;
};
// A paragraph can outlive the view that supplied its coordinates.
// Keep logical bounds with the glyphs and fit them to the current display.
struct VoicePlane
{
    const Pixel *pixels = nullptr;
    int x=0, y=0, w=0, h=0;
    unsigned sourceW=0, sourceH=0;
    bool docked=false;

    Rect project(Rect area) const
    {
        float sx=area.w/sourceW, sy=area.h/sourceH;
        return {area.x+x*sx,area.y+y*sy,w*sx,h*sy};
    }
};
}
