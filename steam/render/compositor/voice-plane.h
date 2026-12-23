#pragma once
#include "../maps.h"
#include "presentation.h"

namespace native {
// A paragraph can outlive the view that supplied its coordinates.
// Keep logical bounds with the glyphs and fit them to the current display.
struct VoicePlane
{
    const Pixel *pixels = nullptr;
    int x=0, y=0, w=0, h=0;
    ViewSpace space{};
    bool docked=false;

    Rect project(Rect area) const
    {
        return Projection{space,area}.project({float(x),float(y),float(w),float(h)});
    }
};
}
