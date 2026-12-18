#pragma once

// The last pixel belongs to the rectangle. Preserve the empty sentinel and
// normalization used by the game, including single-pixel intersections.
template<class Box>
static __forceinline Box intersectInclusive(const Box &a, const Box &b)
{
    Box result;
    if (b.right < a.left || b.left > a.right || b.top > a.bottom || b.bottom < a.top) {
        result.left = result.top = result.right = result.bottom = -1;
        return result;
    }
    int x = a.left > b.left ? a.left : b.left;
    int y = a.top > b.top ? a.top : b.top;
    int r = a.right < b.right ? a.right : b.right;
    int d = a.bottom < b.bottom ? a.bottom : b.bottom;
    result.left = x < r ? x : r;
    result.right = x < r ? r : x;
    result.top = y < d ? y : d;
    result.bottom = y < d ? d : y;
    return result;
}
