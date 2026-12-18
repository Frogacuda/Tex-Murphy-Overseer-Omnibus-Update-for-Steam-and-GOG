// These hooks have callers even though their retail implementations are empty.
extern "C" void HeapShutdownHook() {}
extern "C" void ProfileHook4497E3() {}

#pragma pack(push, 1)
struct ValueControl {
    char gap[0x84];
    int initial, current;
    void reset();
};
void ValueControl::reset() { current = initial; }

struct SlotEntry {
    short id;
    char data[8];
    unsigned char active;
};
static_assert(sizeof(SlotEntry) == 11);

struct SmallSlotList {
    unsigned savedCanvasState;
    class Canvas* surface;
    char reserved08[12];
    void *firstBuffer,*secondBuffer;
    char reserved1c[13];
    SlotEntry entries[15];
    SlotEntry* cursor;
    char reservedD2[0xe6-0xd2];
    class Font* font;
    SlotEntry* take();
    SlotEntry* find(int);
    void clear(SlotEntry*);
    void release();
};

struct LargeSlotList {
    char gap[0x0c];
    int third, second, first;
    char reserved[8];
    struct Tag { short id; unsigned char flags; } tags[110];
    SlotEntry entries[36];
    SlotEntry* cursor;
    char reserved2fa[8];
    int tagCount;
    SlotEntry* take();
    SlotEntry* find(int);
    void clear(SlotEntry*);
    void remove(int);
    void reset(int, int, int);
};

SlotEntry* SmallSlotList::find(int id)
{
    for (auto& entry : entries) if (entry.id == id) return &entry;
    return nullptr;
}

SlotEntry* LargeSlotList::find(int id)
{
    for (auto& entry : entries) if (entry.id == id) return &entry;
    return nullptr;
}

void SmallSlotList::clear(SlotEntry* slot) { slot->id = -1; slot->active = 0; }
void LargeSlotList::clear(SlotEntry* slot) { slot->id = -1; slot->active = 0; }

void LargeSlotList::remove(int id)
{
    if (auto* slot = find(id)) {
        slot->id = -1;
        slot->active = 0;
    }
}

void LargeSlotList::reset(int a, int b, int c)
{
    first = a;
    second = b;
    third = c;
    for (int i = 0; i < tagCount; ++i) {
        tags[i].id = -1;
        tags[i].flags = 0;
    }
}

struct RetailRichEditDocument {
    char gap[0x2a2];
    int dirty;
    void invalidateObjectCache();
};
void RetailRichEditDocument::invalidateObjectCache() { dirty = 1; }

struct PuzzleCells {
    char gap[0x10dd];
    int values[1]; // first word of the variable-length tail
    int mapped(int, int, int);
    int cell(int row, int stride, int column);
};
int PuzzleCells::cell(int row, int stride, int column)
{
    const auto* words = reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + sizeof(gap));
    return words[row * stride + column];
}

struct PuzzleChain {
    using Piece = PuzzlePiece;
    char gap[0x109c];
    Piece *last, *first, *search;
    __forceinline Piece* find(Piece* start, int x, int y)
    {
        auto piece = start;
        while (piece && !piece->contains(x, y)) piece = piece->previous;
        search = piece ? piece->previous : nullptr;
        return piece;
    }
    Piece* firstAt(int, int);
    Piece* nextAt(int, int);
    void append(Piece*);
    void unlink(Piece*);
};
void PuzzleChain::unlink(Piece* piece)
{
    auto* next = piece->next;
    auto* previous = piece->previous;
    if (previous) previous->next = next;
    else first = next;
    if (next) next->previous = previous;
    else last = previous;
}

struct NineCells {
    char gap[0x4db];
    unsigned char cells[9];
    void update(const unsigned char*, int);
};
void NineCells::update(const unsigned char* data, int)
{
    for (int i = 0; i < 9; ++i) cells[i] = data[i];
}

struct ProfileFields {
    char gap[0x41];
    unsigned fields[5];
    void read(unsigned*);
    void write(const unsigned*);
};
void ProfileFields::read(unsigned* out) { memcpy(out, fields, sizeof(fields)); }
void ProfileFields::write(const unsigned* in) { memcpy(fields, in, sizeof(fields)); }

struct SaveRow {
    unsigned char data[0x11b];
};
struct SaveRows { void clear(SaveRow*); };
void SaveRows::clear(SaveRow* row)
{
    auto* data = row->data;
    if (data[0x8a]) {
        data[0x8a] = data[0x18] = data[0x21] = data[0x53] = 0;
        data[0x86] = data[0x11a] = data[0x46] = data[0x40] = 0;
    }
}


struct FlagPage {
    unsigned char gap[0x120], bits[1];
    int test(int);
};
int FlagPage::test(int index)
{
    return (bits[index / 8] & (1u << (index % 8))) != 0;
}
#pragma pack(pop)



extern "C" void dim555(unsigned short* dst, const unsigned short* src)
{
    *dst = static_cast<unsigned short>((*src & 0x7bde) >> 1);
}
extern "C" void dimRGB(unsigned* dst, const unsigned* src)
{
    *dst = (*src & 0xff000000) | ((*src & 0x00fefefe) >> 1);
}
extern "C" void dimUpperRGB(unsigned* dst, const unsigned* src)
{
    *dst = (*src & 0xfefefe00) >> 1;
}
// Disabled pixel callbacks in the format dispatch tables.
extern "C" void skipSpan(void*, int, void*, int, int) {}
extern "C" void skipPixel(void*, const void*) {}

#pragma pack(push, 1)
struct BinaryCells { int valid(const unsigned char*, int); };
int BinaryCells::valid(const unsigned char* cells, int count)
{
    for (int i = 0; i < count; ++i)
        if (cells[i] > 1) return 0;
    return 1;
}

struct BoardChain {
    struct Tile { char gap[0x69]; Tile *next, *previous; };
    char gap[0x7a1];
    Tile *last, *first;
    void append(Tile*);
    void unlink(Tile*);
};

void BoardChain::unlink(Tile* tile)
{
    auto* next = tile->next;
    auto* previous = tile->previous;
    if (previous) previous->next = next;
    else first = next;
    if (next) next->previous = previous;
    else last = previous;
}

struct StartupObject55B718 { __declspec(noinline) ~StartupObject55B718(); };
StartupObject55B718::~StartupObject55B718() {}

struct PanelValue {
    char gap[0x3dc];
    int value;
    void set(int);
};
void PanelValue::set(int next) { value = next; }

struct MenuValue {
    char gap[0x123];
    int value;
    void set(int);
};
void MenuValue::set(int next) { value = next; }

struct RecordRange {
    char gap[0x20];
    int first, second;
    int getFirst();
    int getSecond();
};
int RecordRange::getFirst() { return first; }
int RecordRange::getSecond() { return second; }
#pragma pack(pop)

// Walk the circular slot bank once. A full bank reuses the starting slot.
// The cursor always points to the slot following the returned one.
template<unsigned N>
static __forceinline SlotEntry* takeSlot(SlotEntry (&entries)[N], SlotEntry*& cursor)
{
    SlotEntry* selected = cursor;
    for (unsigned i = 0; i < N; ++i) {
        if (selected->id == -1 || !(selected->active & 3)) break;
        if (++selected == entries + N) selected = entries;
    }
    cursor = selected + 1 == entries + N ? entries : selected + 1;
    return selected;
}

SlotEntry* SmallSlotList::take() { return takeSlot(entries, cursor); }
SlotEntry* LargeSlotList::take() { return takeSlot(entries, cursor); }

// Both chains accept reused nodes. Always terminate the new tail.
template<class Node>
static __forceinline void appendNode(Node*& first, Node*& last, Node* node)
{
    if (last) {
        node->previous = last;
        last->next = node;
        last = node;
    } else {
        first = last = node;
        node->previous = nullptr;
    }
    node->next = nullptr;
}

void PuzzleChain::append(Piece* piece) { appendNode(first, last, piece); }
void BoardChain::append(Tile* tile) { appendNode(first, last, tile); }

#pragma pack(push, 1)
struct BindingTable {
    struct Entry { unsigned code; char reserved[7]; };
    char prefix[0x113];
    Entry entries[20];
    char gap[4];
    int count;
    int indexOf(unsigned);
};

struct BoardPath {
    char prefix[0x183b];
    unsigned path[100];
    unsigned goals[4];
    char reserved[4];
    unsigned* shortest;
    char gap[0x19fb - 0x19e3];
    int* bestLength;
    char tail[8];
    int length;
    void consider(unsigned);
};

struct ImageStrip {
    struct Sheet { unsigned reserved[2]; int width, height; };
    unsigned mode, value;
    int count;
    Sheet* source;
    unsigned x, y;
    int width, height;
    unsigned interval, enabled, step, options;
    char reserved[0x134 - 0x30];
    int current, previous;
    void setFrames(unsigned, int, unsigned, unsigned, unsigned, unsigned, unsigned);
    void setValue(unsigned);
};
#pragma pack(pop)

int BindingTable::indexOf(unsigned code)
{
    int i = 0;
    while (i < count && entries[i].code != code) ++i;
    return i == count ? -1 : i;
}

void BoardPath::consider(unsigned position)
{
    for (unsigned goal : goals) {
        if (goal != position) continue;
        if (*bestLength > length) {
            for (int i = 0; i < length; ++i) shortest[i] = path[i];
            *bestLength = length;
        }
        return;
    }
}

void ImageStrip::setFrames(unsigned sheet, int frames, unsigned left, unsigned top,
                           unsigned delay, unsigned stride, unsigned flags)
{
    source = reinterpret_cast<Sheet*>(sheet);
    if (!source) {
        mode = enabled = 0;
        return;
    }
    count = frames;
    width = source->width / frames;
    height = source->height;
    x = left;
    y = top;
    interval = delay;
    step = frames == 1 ? 0 : stride;
    options = flags;
    mode = 2;
    value = 0;
    enabled = 1;
}

void ImageStrip::setValue(unsigned setting)
{
    mode = 1;
    value = setting;
    source = nullptr;
    count = width = height = 0;
    x = y = interval = step = 0;
    enabled = 1;
    current = 0;
    previous = -1;
}

PuzzlePiece* PuzzleChain::firstAt(int x, int y) { return find(last, x, y); }
PuzzlePiece* PuzzleChain::nextAt(int x, int y) { return find(search, x, y); }

extern "C" unsigned char cellOrder[];
int PuzzleCells::mapped(int index, int, int)
{
    const auto* words = reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + sizeof(gap));
    return words[cellOrder[index]];
}
