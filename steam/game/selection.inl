// Original hit regions are deliberately asymmetric at 210 and 420.
struct DirectionPad {
    int direction(int x, int y);
};

int DirectionPad::direction(int x, int y)
{
    if (x >= 420) return y < 160 ? 5 : y < 320 ? 6 : 7;
    if (x >= 210) return y < 240 ? 4 : 0;
    return y < 160 ? 3 : y < 320 ? 2 : 1;
}

#pragma pack(push, 1)
struct SelectionHistory {
    char reserved[0x116];
    unsigned current;
    char gap[0x222 - 0x11a];
    int count;
    unsigned char active;
    unsigned position;
    char padding[0x2f3 - 0x22b];
    int selected, offset;
    char name[1];
    SelectionHistory* initialize(unsigned);
};

struct TimedMarkers {
    struct Marker {
        short x, y;
        signed char direction;
        unsigned char flags;
        unsigned reserved;
    };
    char gap[0x207];
    Marker items[30];
    int place(int, int, int);
    int sweep(int,int,int);
    void advance();
};
#pragma pack(pop)

SelectionHistory* SelectionHistory::initialize(unsigned address)
{
    selected = -1;
    offset = current = active = 0;
    auto source = reinterpret_cast<const char*>(address);
    auto destination = reinterpret_cast<char*>(this) + 0x2fb;
    while ((*destination++ = *source++) != 0) {}
    count = position = 0;
    return this;
}

int TimedMarkers::place(int x, int y, int type)
{
    for (auto& marker : items) {
        if (marker.flags) continue;
        marker.direction = static_cast<signed char>(type);
        marker.x = static_cast<short>(x);
        marker.y = static_cast<short>(y);
        marker.flags = 5;
        return 1;
    }
    return 0;
}

// Region records occupy ten bytes after the index. The original handler
// sorted endpoints into scratch space and never published the result.
void ScriptMachine::skipRegion() { cursor += 11; }

// Match the first isolated dot, skipping runs such as the parent path "..".
// The dot occupies the low byte. The other three bytes ignore ASCII case.
extern "C" unsigned pathExtension(const unsigned char* name)
{
    if (!name) return 0;
    unsigned previous = 0;
    while (*name) {
        if (*name == '.' && previous != '.' && name[1] != '.') break;
        previous = *name++;
    }
    unsigned value = 0;
    for (unsigned i = 0; i < 4 && name[i]; ++i)
        value |= unsigned(name[i]) << (8*i);
    return value & 0xdfdfdfffu;
}

struct BlockHeader {
    unsigned reserved[2], used, length, padding;
};

extern "C" unsigned nextAvailableBlock(const unsigned* arena, unsigned current)
{
    const unsigned limit = arena[1];
    do {
        auto block = reinterpret_cast<const BlockHeader*>(current);
        current += sizeof(BlockHeader) + block->length;
    } while (current < limit && reinterpret_cast<const BlockHeader*>(current)->used);
    return current;
}

struct MotionTrack {
    int count;
    unsigned reserved[3], first;
    unsigned at(float);
};

unsigned MotionTrack::at(float time)
{
    unsigned key = first;
    for (int i = 0; i < count; ++i, key += 48) {
        if (*reinterpret_cast<const float*>(key) >= time) return key;
    }
    return key - 48;
}

void TimedMarkers::advance()
{
    for (auto& marker:items) {
        if (!(marker.flags&1)) continue;
        if (marker.flags&4) {
            marker.flags&=~4;
            continue;
        }
        int next=marker.x+40*marker.direction;
        if (next<0 || next>=720 || sweep(marker.x,marker.y,next)) marker.flags=0;
        else marker.x=static_cast<short>(next);
    }
}
