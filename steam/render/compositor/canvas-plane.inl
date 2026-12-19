using CanvasAddress = Pixel **(__thiscall *)(P, Pixel **, int, int);
Pixel *canvasRow(P canvas, int y)
{
    Pixel *row = nullptr;
    at<CanvasAddress>(at<P>(canvas, 0), 4)(canvas, &row, 0, y);
    return row;
}

#include "plane-update.inl"
