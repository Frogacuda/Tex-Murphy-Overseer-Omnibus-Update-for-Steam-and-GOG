#pragma once
#include "heap-layout.h"

namespace game_heap
{
using Block = GameSegment::Block;
constexpr unsigned capacity = 32;
constexpr unsigned header = sizeof(Block);
constexpr unsigned threshold = 0x12000;

inline bool within(const GameSegment &segment, const Block *block)
{
    return reinterpret_cast<const unsigned char *>(block) < segment.end;
}

inline unsigned char *take(GameSegment &segment, unsigned request)
{
    // Reserve three trailing bytes and align the next header to a word.
    const unsigned size = (request + 6u) & ~3u;
    if (!segment.base || segment.bytes - segment.occupied < request + 19) return nullptr;
    auto block = segment.available ? segment.available : segment.base;
    for (; within(segment, block); block = block->next())
    {
        if (block->used || block->bytes < size) continue;
        Block *following = block->next();
        if (block->bytes > size + 80)
        {
            unsigned remaining = block->bytes - size - header;
            block->bytes = size;
            auto tail = block->next();
            tail->marker = 0xbebaad1b;
            tail->used = 0;
            tail->bytes = remaining;
            tail->distanceToPrevious = size + header;
            if (within(segment, following))
                following->distanceToPrevious = remaining + header;
            segment.available = tail;
        }
        else if (segment.available == block)
        {
            while (within(segment, following) && following->used) following = following->next();
            segment.available = following;
        }
        block->used = 0xed0c11a0;
        block->reserved = 0;
        segment.occupied += block->bytes + header;
        ++segment.allocations;
        return block->data();
    }
    segment.available = nullptr;
    return nullptr;
}

inline void release(GameSegment &segment, unsigned char *data)
{
    auto block = reinterpret_cast<Block *>(data - header);
    segment.occupied -= block->bytes + header;
    --segment.allocations;
    block->used = 0;
    Block *following = block->next();
    if (block->distanceToPrevious)
    {
        auto previous = reinterpret_cast<Block *>(data - header - block->distanceToPrevious);
        if (!previous->used)
        {
            previous->bytes += block->bytes + header;
            if (within(segment, following)) following->distanceToPrevious += block->distanceToPrevious;
            if (segment.available == block) segment.available = previous;
            block = previous;
        }
    }
    if (within(segment, following) && !following->used)
    {
        if (segment.available == following) segment.available = block;
        auto after = following->next();
        if (within(segment, after)) after->distanceToPrevious += following->distanceToPrevious;
        block->bytes += following->bytes + header;
    }
    if (!segment.allocations) segment.available = segment.base;
}

// The two preferred segment indices are hints. Never use the one-past-
// end index when a scan fails or a new segment cannot be created.
template<class Create>
unsigned char *reserve(GameSegment *segments, unsigned &count, unsigned &cursor,
                       unsigned request, Create create)
{
    if (cursor < count)
        if (auto p = take(segments[cursor], request)) return p;
    for (unsigned i = 0; i < count; ++i)
    {
        if (auto p = take(segments[i], request))
        {
            cursor = i;
            return p;
        }
    }
    if (count >= capacity || !create(segments + count)) return nullptr;
    cursor = count++;
    return take(segments[cursor], request);
}
}
