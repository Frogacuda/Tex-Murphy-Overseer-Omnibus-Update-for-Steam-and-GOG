#pragma once

namespace travelList {
constexpr int flags = 128;
constexpr int mapSize = 64;
constexpr int destinations = 41;

inline int place(const unsigned char* map, int id)
{
    if (unsigned(id) >= mapSize || map[id] >= destinations) return -1;
    return map[id];
}
}
