// Item lists store a signed count and eight bytes of list state before
// the ordered item numbers. Capacities are set by the enclosing record.
#pragma pack(push, 1)
struct ItemList {
    short count;
    unsigned char header[8];
    unsigned short* entries()
    {
        return reinterpret_cast<unsigned short*>(this + 1);
    }
};

struct ItemState {
    unsigned char gap[0x5e7], primary[384];
    char firstList[0xa71 - 0x767];
    unsigned char inventory[128];
    char items[0x107b - 0xaf1];
    unsigned char current[394], backup[394];
    char gapToSecondary[0x13ac - 0x138f];
    unsigned char secondary[25];
    char secondList[0x1ba5 - 0x13c5];
    unsigned char saved;
    void restore();
    void save();
    void change(int, int);
    void apply(const signed char*);
    void changePrimary(int, int);
    void changeScene(int, int);
    void changeSecondary(int, int);
};

struct ViewBounds { int x, y, width, height; };
struct ViewSlots {
    char gap[0x1ec0];
    ViewBounds slots[20];
    ViewBounds* lookup(int);
    void read(int, ViewBounds*);
    void write(int, ViewBounds*);
};
#pragma pack(pop)
static_assert(sizeof(ItemList) == 10 && sizeof(ItemState) == 0x1ba6);
static_assert(sizeof(ViewSlots) == 0x2000);

extern "C" unsigned char itemStateChanged;
extern "C" void* moveItemBytes(void*, const void*, unsigned);

extern "C" void ChangeItem(int id, unsigned char action, unsigned char* flags, ItemList* list)
{
    // Each packed list immediately follows its byte flags. There is room
    // for one word per flag before the next record, even for travel (128).
    const unsigned capacity = unsigned(list) - unsigned(flags);
    if (capacity != 384 && capacity != 128 && capacity != 25) return;
    const int count = list->count;
    if (unsigned(id) >= capacity || unsigned(count) > capacity) return;
    if ((flags[id] & 2) && action != 8) return;
    if (action == 8) action = 0;
    auto* ids = list->entries();
    auto* found = findWord(ids, static_cast<unsigned short>(id), count);
    if (action == 1 && !found && unsigned(count) == capacity) return;
    itemStateChanged = 1;
    flags[id] = action ? (flags[id] & 4) | action : 0;
    if (action == 1 && !found) {
        moveItemBytes(ids + 1, ids, count * 2);
        ids[0] = static_cast<unsigned short>(id);
        ++list->count;
    } else if ((action == 0 || action == 2) && found) {
        const int remaining = count - int(found - ids) - 1;
        moveItemBytes(found, found + 1, remaining * 2);
        --list->count;
    }
}

void ItemState::change(int id, int action)
{
    auto* list = reinterpret_cast<ItemList*>(items);
    const int before = list->count;
    ChangeItem(id, static_cast<unsigned char>(action), inventory, list);
    // Item zero stays first when another item is inserted at the front.
    auto* ids = list->entries();
    if (before > 0 && list->count > before && ids[1] == 0) {
        ids[1] = ids[0];
        ids[0] = 0;
    }
}

void ItemState::apply(const signed char* data)
{
    while (*data != -1) {
        ChangeItem(data[0], static_cast<unsigned char>(data[1]), inventory, reinterpret_cast<ItemList*>(items));
        data += 2;
    }
}

void ItemState::changePrimary(int id, int action)
{
    ChangeItem(id, static_cast<unsigned char>(action), primary, reinterpret_cast<ItemList*>(firstList));
}

void ItemState::changeSecondary(int id, int action)
{
    ChangeItem(id, static_cast<unsigned char>(action), secondary, reinterpret_cast<ItemList*>(secondList));
}

void ItemState::restore()
{
    if (!saved) return;
    memcpy(current, backup, sizeof(current));
    saved = 0;
}

void ItemState::save()
{
    if (saved) return;
    memcpy(backup, current, sizeof(backup));
    saved = 1;
}

extern "C" unsigned char viewIndices[20];
ViewBounds* ViewSlots::lookup(int index)
{
    if (unsigned(index) >= 20) return nullptr;
    const unsigned slot = viewIndices[index];
    return slot < 20 ? slots + slot : nullptr;
}

void ViewSlots::read(int index, ViewBounds* out)
{
    auto* slot = lookup(index);
    *out = slot ? *slot : ViewBounds{};
}

void ViewSlots::write(int index, ViewBounds* in)
{
    if (auto* slot = lookup(index)) *slot = *in;
}
