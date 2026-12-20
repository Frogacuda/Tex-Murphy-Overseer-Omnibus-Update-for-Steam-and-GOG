#include "inclusive-rect.h"
#include "panel-events.h"
// Intersections use inclusive edges. Even a one-pixel overlap is valid.
static __forceinline Rect ordered(int x1, int y1, int x2, int y2)
{
    Rect result;
    result.left = x1 < x2 ? x1 : x2;
    result.right = x1 < x2 ? x2 : x1;
    result.top = y1 < y2 ? y1 : y2;
    result.bottom = y1 < y2 ? y2 : y1;
    return result;
}

Rect Rect::Intersect(Rect area)
{
    return intersectInclusive(*this, area);
}

Rect::Rect(int x1, int y1, int x2, int y2, int normalize)
    : left(x1), top(y1), right(x2), bottom(y2)
{
    if (normalize) *this = ordered(x1, y1, x2, y2);
}

int Box::Find(int x, int y)
{
    if (unsigned(count) > 4) return -1;
    for (int i = 0; i < count; ++i) {
        const auto& r = regions[i];
        if (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom)
            return i;
    }
    return -1;
}
