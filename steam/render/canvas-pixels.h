#pragma once
#include <cstdint>
#include <cstring>

namespace raster {
using Color = std::uint32_t;

inline Color unpack16(Color v, bool green6)
{
    return ((v & 31) << 3) | ((v & (green6 ? 0x7e0 : 0x3e0)) << (green6 ? 5 : 6))
         | ((v & (green6 ? 0xf800 : 0x7c00)) << (green6 ? 8 : 9));
}

inline Color pack16(Color v, bool green6)
{
    return ((v >> 3) & 31) | ((v >> (green6 ? 5 : 6)) & (green6 ? 0x7e0 : 0x3e0))
         | ((v >> (green6 ? 8 : 9)) & (green6 ? 0xf800 : 0x7c00));
}

// 24-bit rows need no extra byte at the end, even when tightly packed.
inline Color readColor(const unsigned char *p, int bytes)
{
    Color v=0;
    switch (bytes) {
    case 1: return *p;
    case 2: std::memcpy(&v,p,2); break;
    case 3: std::memcpy(&v,p,3); break;
    case 4: std::memcpy(&v,p,4); break;
    }
    return v;
}
inline void writeColor(unsigned char *p, int bytes, Color v)
{
    switch (bytes) {
    case 1: *p=static_cast<unsigned char>(v); break;
    case 2: std::memcpy(p,&v,2); break;
    case 3: std::memcpy(p,&v,3); break;
    case 4: std::memcpy(p,&v,4); break;
    }
}

inline Color multiply(Color rgb, const unsigned char *row)
{
    return row[rgb&255] | (Color(row[(rgb>>8)&255])<<8) | (Color(row[(rgb>>16)&255])<<16);
}

inline bool depthPass(unsigned flags, unsigned depth, unsigned stored)
{
    if (flags&0x800) return depth<stored;
    if (flags&0x1000) stored&=0x7fff;
    return depth>stored;
}
}
