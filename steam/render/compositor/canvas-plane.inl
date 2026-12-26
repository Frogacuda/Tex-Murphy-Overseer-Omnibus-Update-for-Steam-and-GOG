using CanvasAddress = Pixel **(__thiscall *)(P, Pixel **, int, int);
Pixel *canvasRow(P canvas, int y)
{
    Pixel *row = nullptr;
    at<CanvasAddress>(raster::state(canvas).methods, 4)(canvas, &row, 0, y);
    return row;
}

#include "plane-update.inl"
