// These constructor entry points are used by the game's array initializers.
struct EmptyBase { EmptyBase(); };
EmptyBase::EmptyBase() {}

struct RetailPair {
    int first, second;
    RetailPair();
};
RetailPair::RetailPair() : first(0), second(0) {}

struct RetailBounds {
    int left, top, right, bottom;
    RetailBounds();
};
RetailBounds::RetailBounds() : left(0), top(0), right(0), bottom(0) {}

struct RetailRange {
    int start, end, count;
    RetailRange();
};
RetailRange::RetailRange() : start(-1), end(-1), count(0) {}


struct ThreeBytes { unsigned char blue, green, red; };

struct PairedTriples {
    char reserved[0x50];
    ThreeBytes first, second;
    void setSecond(ThreeBytes);
    void setFirst(ThreeBytes);
    void getFirst(ThreeBytes*);
    void setFirstRGB(unsigned, unsigned, unsigned);
    void setSecondRGB(unsigned, unsigned, unsigned);
};

void PairedTriples::setFirst(ThreeBytes value) { first = value; }
void PairedTriples::setSecond(ThreeBytes value) { second = value; }
void PairedTriples::getFirst(ThreeBytes* out) { *out = first; }

void PairedTriples::setFirstRGB(unsigned r, unsigned g, unsigned b)
{
    first = {static_cast<unsigned char>(b), static_cast<unsigned char>(g), static_cast<unsigned char>(r)};
}

void PairedTriples::setSecondRGB(unsigned r, unsigned g, unsigned b)
{
    second = {static_cast<unsigned char>(b), static_cast<unsigned char>(g), static_cast<unsigned char>(r)};
}

// This raster uses a table of row addresses instead of offsets from a base.
struct ByteCursor { unsigned address; };

class ByteRaster {
    char reserved[8];
    unsigned pitch;
    char reserved0C[0x3c];
    const unsigned* rows;
    char reserved4C[0x44];
    unsigned ink;
public:
    ByteCursor pixelAt(int, int);
    ByteCursor retreat(ByteCursor, int);
    ByteCursor advance(ByteCursor, int);
    ByteCursor nextRow(ByteCursor, int);
    void setInk(unsigned);
};

ByteCursor ByteRaster::pixelAt(int x, int y) { return {rows[y] + x}; }
ByteCursor ByteRaster::retreat(ByteCursor p, int n) { return {p.address - n}; }
ByteCursor ByteRaster::advance(ByteCursor p, int n) { return {p.address + n}; }
ByteCursor ByteRaster::nextRow(ByteCursor p, int n) { return {p.address + pitch - n}; }
void ByteRaster::setInk(unsigned value) { ink = (value & 255) != 0; }

#pragma pack(push, 1)
class ScoreHistory {
    char reserved[0x1dd];
    unsigned group;
    // Each page starts at a clue index. The largest group contains 37
    // clues, so byte indices allow even a one-clue-per-page layout.
    unsigned char pages[40];
    int position;
public:
    unsigned back();
    unsigned current();
    void push(unsigned);
};
#pragma pack(pop)

unsigned ScoreHistory::back()
{
    // Painting pushes the next boundary again. Slot one is page zero.
    position = position > 2 && position <= 40 ? position - 2 : 1;
    return current();
}

unsigned ScoreHistory::current()
{
    return position >= 1 && position <= 40 ? pages[position-1] : 0;
}

void ScoreHistory::push(unsigned value)
{
    if (unsigned(position) < sizeof(pages) && value <= 255)
        pages[position++] = static_cast<unsigned char>(value);
}
static_assert(sizeof(ScoreHistory) == 0x20d);

// The settings block is copied as a unit. The first two values also have
// individual setters in the same dispatch table.
class ModeSettings {
    char reserved[0x1c];
    unsigned settings[11];
    char reserved48[0x100];
    unsigned firstFlag, secondFlag, extendedFlag;
public:
    int apply(const unsigned*);
    int setFirst(unsigned);
    int setSecond(unsigned);
    int selectMode(unsigned, unsigned, unsigned);
    int updateMode(unsigned, unsigned, unsigned);
};

int ModeSettings::apply(const unsigned* source)
{
    if (source)
        for (int i = 0; i < 11; ++i) settings[i] = source[i];
    return 0;
}

int ModeSettings::setFirst(unsigned value)
{
    settings[0] = value;
    return 0;
}

int ModeSettings::setSecond(unsigned value)
{
    settings[1] = value;
    return 0;
}

int ModeSettings::selectMode(unsigned first, unsigned second, unsigned extended)
{
    if (extended != 1) return second == 1 ? 2 : 1;
    if (first > 1 || second > 1) return 0;
    return 3 + 2 * first + second;
}

int ModeSettings::updateMode(unsigned first, unsigned second, unsigned extended)
{
    firstFlag = first;
    secondFlag = second;
    extendedFlag = extended;
    settings[4] = selectMode(first, second, extended);
    settings[5] = second ? 2 : 1;
    return 0;
}

#pragma pack(push, 1)
struct DisplayArea { int left, top, right, bottom; };

template<int Offset, int Capacity>
struct AreaBuffer {
    char reserved[Offset];
    int count;
    DisplayArea areas[Capacity];
    void append(DisplayArea area)
    {
        if (count < Capacity) areas[count++] = area;
    }
};
struct DisplayAreaList : AreaBuffer<0x256, 40> { void add(DisplayArea); };
struct DialogAreaList : AreaBuffer<0x131, 10> { void add(DisplayArea); };

void DisplayAreaList::add(DisplayArea area) { append(area); }
void DialogAreaList::add(DisplayArea area) { append(area); }
#pragma pack(pop)

#include "../ui/input-drain.h"
extern "C" int filterInput(const InputMessage* event)
{
    if (!event) return 1002;
    unsigned id = event->message;
    // WM_KEYDOWN through WM_CHAR, or WM_MOUSEMOVE through WM_RBUTTONDBLCLK.
    if ((id >= 0x100 && id <= 0x102) || (id >= 0x200 && id <= 0x206))
        return 0x8001;
    return 0x8000;
}

extern "C" unsigned short* findWord(unsigned short* data, unsigned short target, unsigned count)
{
    for (; count; --count, ++data)
        if (*data == target) return data;
    return nullptr;
}

#pragma optimize("s", on)
extern "C" char* ReverseStringInPlace(char* text)
{
    char* end = text;
    while (*end) ++end;
    if (end == text) return text;
    for (char* begin = text; begin < --end; ++begin) {
        char first = *begin;
        *begin = *end;
        *end = first;
    }
    return text;
}
#pragma optimize("", on)

#pragma pack(push, 1)
struct WordIndex {
    char reserved[0x2e];
    unsigned count;
    unsigned short entries[1];
    int indexOf(unsigned key);
};
#pragma pack(pop)

int WordIndex::indexOf(unsigned key)
{
    auto entry = findWord(entries, static_cast<unsigned short>(key), count);
    return entry ? static_cast<int>(entry - entries) : -1;
}

#pragma pack(push, 1)
struct GameFlagArray {
    char reserved[0x1ba6];
    unsigned words[1]; // variable-length storage in the enclosing record
    int contains(int id);
    void set(int id);
};
#pragma pack(pop)

int GameFlagArray::contains(int id)
{
    return (words[id / 32] & (1u << (id & 31))) != 0;
}

void GameFlagArray::set(int id)
{
    words[id / 32] |= 1u << (id & 31);
}
