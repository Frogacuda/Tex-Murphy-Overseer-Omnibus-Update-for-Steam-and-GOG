#include "brain-travel.h"

extern "C" void __fastcall BrainMove(P dlg, void *, int *x, int *y, int *level, char *cell, int tx, int ty)
try
{
    if (!display || display->inactive || display->changingFocus || GetForegroundWindow() != display->window)
        return;
    auto dirs = game<POINT *>(0x53a680);
    auto direction = game<void(__thiscall *)(P, int, int, int *, int *)>(0x4134ea);
    auto enter = game<int(__thiscall *)(P, int, int, int *, char *)>(0x413135);
    auto record = game<gameAbi::Method<void, int, int>>(0x4106b0);
    auto paint = game<gameAbi::Method<void, int, int, int>>(0x4119f6);
    int startX = *x, startY = *y;
    int blocked = brain::travel(*x, *y, tx, ty,
        [&](int dx, int dy, int *heading, int *side) { direction(dlg, dx, dy, heading, side); },
        [&](int dir) {
            int nx = *x + dirs[dir].x, ny = *y + dirs[dir].y;
            if (!brain::inside(nx, ny) || !enter(dlg, nx, ny, level, cell))
                return false;
            *x = nx;
            *y = ny;
            return true;
        },
        [&](int px, int py) { record(dlg, px, py); },
        [&](int px, int py) {
            paint(dlg, px, py, 3);
            at<gameAbi::Method<void>>(at<P>(dlg, 0), 0xf4)(dlg);
        });
    at<unsigned>(dlg, 0xb74) += blocked;
    if (std::abs(tx - startX) > 50 || std::abs(ty - startY) > 50)
        report("Brain move %d,%d to %d,%d reached %d,%d level %d", startX, startY, tx, ty, *x, *y, *level);
}
OV_FAILURE_VOID
