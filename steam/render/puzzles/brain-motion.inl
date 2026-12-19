namespace brain
{
constexpr int inset = 15, right = 640 - inset, bottom = 480 - inset;
constexpr bool inside(int x, int y)
{
    return x >= inset && x < right && y >= inset && y < bottom;
}

// The vessel map must see every pixel, including junctions and the goal.
// Rendering each intermediate pixel can block the message loop for seconds.
template<class Direction, class Step, class Record, class Draw>
int travel(int &x, int &y, int tx, int ty, Direction direction, Step step, Record record, Draw draw)
{
    tx = std::clamp(tx, inset, right - 1);
    ty = std::clamp(ty, inset, bottom - 1);
    const int limit = std::max(std::abs(tx - x), std::abs(ty - y));
    int moved = 0, blocked = 0;
    for (int i = 0; i < limit && (x != tx || y != ty); ++i)
    {
        int heading = 0, side = 1;
        direction(tx - x, ty - y, &heading, &side);
        bool accepted = false;
        for (int delta : {0, side, -side, 2 * side, -2 * side})
        {
            if (!step((heading + delta) & 7))
                continue;
            accepted = true;
            break;
        }
        if (!accepted)
        {
            // The same five directions would fail for the rest of this move.
            blocked = limit - i;
            break;
        }
        ++moved;
        record(x, y);
        // The legacy draw checks this rectangle and ends the modal dialog.
        if (x >= 216 && x <= 230 && y >= 176 && y <= 190)
            break;
    }
    if (moved)
        draw(x, y);
    return blocked;
}
}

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
