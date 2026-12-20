#pragma once
#include <algorithm>
#include <cstdlib>
#include <initializer_list>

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
