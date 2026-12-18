#include <cassert>
#include <cstdio>
#include <cstring>
#include <random>
#include "../game/segment-pool.h"

using namespace game_heap;

static void verify(const GameSegment &s)
{
    unsigned occupied = 0, count = 0, distance = 0;
    bool previousFree = false, seenHint = !s.available;
    Block *b = s.base;
    for (; within(s, b); b = b->next())
    {
        assert(b->marker == 0xbebaad1b && b->distanceToPrevious == distance);
        assert(b->bytes && !(b->bytes & 3));
        assert(!previousFree || b->used);
        previousFree = !b->used;
        if (b == s.available) seenHint = true;
        distance = header + b->bytes;
        if (b->used) { ++count; occupied += distance; }
    }
    assert(reinterpret_cast<unsigned char *>(b) == s.end);
    assert(seenHint || b == s.available);
    assert(count == s.allocations && occupied == s.occupied);
}

int main()
{
    constexpr unsigned extent = 4096;
    static GameSegment pool[capacity]{};
    alignas(4) static unsigned char memory[capacity][extent];
    auto create = [=](GameSegment *s) {
        unsigned index = unsigned(s - pool);
        assert(index < capacity);
        s->bytes = extent;
        s->base = s->available = reinterpret_cast<Block *>(memory[index]);
        *s->base = {0xbebaad1b, 0, 0, extent - header, 0};
        s->end = memory[index] + extent;
        return true;
    };
    unsigned count = 0, cursor = 0;
    unsigned char *full[capacity];
    for (auto &slot : full)
    {
        slot = reserve(pool, count, cursor, extent - header - 4, create);
        assert(slot);
    }
    assert(count == capacity);
    auto overflow = reserve(pool, count, cursor, 1, create);
    assert(!overflow && cursor < count);
    for (unsigned i = 0; i < count; ++i) release(pool[i], full[i]);

    struct Entry { unsigned char *data; unsigned size, segment; };
    Entry entries[256]{};
    std::mt19937 rng(318);
    for (unsigned step = 0; step < 100000; ++step)
    {
        unsigned index = rng() % 256;
        Entry &e = entries[index];
        if (e.data)
        {
            for (unsigned j = 0; j < e.size; ++j) assert(e.data[j] == index);
            release(pool[e.segment], e.data);
            verify(pool[e.segment]);
            e = {};
        }
        else
        {
            unsigned request = rng() % 1700;
            auto data = reserve(pool, count, cursor, request, create);
            if (!data) continue;
            e = {data, request, cursor};
            memset(data, index, request);
            verify(pool[cursor]);
        }
    }
    for (auto &e : entries) if (e.data) release(pool[e.segment], e.data);
    for (auto &s : pool) { verify(s); assert(!s.occupied && s.base->bytes == extent - header); }
    puts("Verified pool exhaustion and 100000 segment operations.");
}
