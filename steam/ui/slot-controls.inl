extern "C" unsigned char _BitScanReverse(unsigned long*,unsigned long);
extern "C" unsigned char _BitScanForward(unsigned long*,unsigned long);
#pragma intrinsic(_BitScanForward,_BitScanReverse)

struct SlotIndex { int Next(); };
int SlotIndex::Next()
{
    // Append until slot 999 is reached, then reuse the first gap.
    unsigned long bit;
    int last=-1;
    for (int i=31;i>=0;--i)
        if (_BitScanReverse(&bit,sceneWorkspace[i])) {
            last=i*32+int(bit);
            break;
        }
    if (last<999) return last+1;
    for (int i=0;i<32;++i)
        if (_BitScanForward(&bit,~sceneWorkspace[i])) {
            int slot=i*32+int(bit);
            return slot<999 ? slot : 999;
        }
    return 999;
}

#pragma pack(push,1)
struct SelectionBox {
    short left, top, right, bottom;
    bool contains(int x,int y) const
    {
        return left<=x && x<=right && top<=y && y<=bottom;
    }
};
struct ShelfView {
    char prefix[0x7a];
    SelectionBox slots[81];
    int capacity;
    void paint(int,int);
    void fill();
    int itemAt(int,int,int*);
};
struct SaveChoice {
    struct Ops {
        void* prefix[5];
        void (__thiscall* help)(SaveChoice*);
    } *ops;
    char gap[0x108-4];
    struct List { void update(); } *list;
    int save();
    void command(Window*,int);
};
struct CenterPanel {
    struct Ops {
        void* prefix[0xbc/4];
        void (__thiscall* move)(CenterPanel*,int,int);
    } *ops;
    char gap[16];
    Rect bounds;
    char pad[0x101-0x24];
    Canvas* target;
    void draw(int);
    void initialize();
};
#pragma pack(pop)

void ShelfView::fill()
{
    auto* list=reinterpret_cast<ItemList*>(inventoryPlayer.firstList);
    int start=*reinterpret_cast<short*>(list->header);
    int count=list->count-start;
    if (capacity<count) count=capacity;
    auto* entries=reinterpret_cast<short*>(list->entries())+start;
    int i=0;
    for (;i<count;++i) paint(i,entries[i]<0 ? -2 : entries[i]);
    for (;i<capacity;++i) paint(i,-1);
}
void SaveChoice::command(Window* sender,int)
{
    auto* dialog=reinterpret_cast<Dialog*>(this);
    switch (sender->GetID()) {
    case 1: if (!save()) dialog->EndDialog(0); break;
    case 2: dialog->EndDialog(0); break;
    case 9: ops->help(this); break;
    case 2004: list->update(); break;
    }
}
void CenterPanel::initialize()
{
    auto* screen=reinterpret_cast<RasterSurface*>(windowManager->Screen());
    int y=(screen->height-span(bounds.top,bounds.bottom))/2;
    int x=(screen->width-span(bounds.left,bounds.right))/2;
    ops->move(this,x,y);
    target->fill=1;
    draw(0);
}
void ToolbarHit::show()
{
    reinterpret_cast<ListBox*>(this)->enableList();
    auto* bounds=reinterpret_cast<Rect*>(reinterpret_cast<char*>(this)+20);
    for (auto* area:areas) area->ShiftDraw(bounds->left,bounds->top);
    reinterpret_cast<Window*>(this)->SetFocus();
}

struct PaletteTable {
    void* pixels;
    unsigned colors[70];
    int selected;
    PaletteTable();
};
PaletteTable::PaletteTable()
{
    selected=-1;
    pixels=reserveBuffer(1024);
    unsigned ink;
    auto* screen=windowManager->Screen();
    unsigned blue=*screen->operations->color(screen,&ink,0,148,252);
    screen=windowManager->Screen();
    colors[0]=*screen->operations->color(screen,&ink,0,192,0);
    for (int i=1;i<70;++i) colors[i]=blue;
}

struct SavedPuzzleBits {
    void read(int,unsigned char*);
    void write(int,unsigned char*);
};
void PuzzleBits::update(int id,int index,int set)
{
    // The active slot always marks the bit, including on a clear request.
    if (id==slot) { Mark(index); return; }
    unsigned char saved[16];
    auto* player=reinterpret_cast<SavedPuzzleBits*>(&playerServices);
    player->read(id,saved);
    auto mask=static_cast<unsigned char>(1u<<(index%8));
    if (set) saved[index/8]|=mask;
    else saved[index/8]&=~mask;
    player->write(id,saved);
}

int ShelfView::itemAt(int x,int y,int* position)
{
    for (int slot=0;slot<capacity;++slot) {
        if (!slots[slot].contains(x,y)) continue;
        auto* list=reinterpret_cast<ItemList*>(inventoryPlayer.firstList);
        // A hit on an empty slot still reports its position.
        *position=*reinterpret_cast<short*>(list->header)+slot;
        if (*position>=list->count) return -1;
        return static_cast<short>(list->entries()[*position]);
    }
    return -1;
}

#pragma pack(push,1)
struct HitArea {
    char prefix[16];
    struct Origin { char prefix[20]; int x,y; } *parent;
    char gap[8];
    signed char items[13];
    char padding[0xda-0x29];
    int selected;
    char reserved[4];
    SelectionBox* boxes;
    int Hit(int,int);
};
#pragma pack(pop)

extern "C" unsigned char itemCodes[][9];
int HitArea::Hit(int x,int y)
{
    x-=parent->x;
    y-=parent->y;
    for (int i=0;i<13;++i) {
        if (!boxes[i].contains(x,y)) continue;
        if (items[i]<0) break;
        selected=i;
        return itemCodes[items[i]][0];
    }
    selected=-1;
    return -1;
}

struct Selections { int FindGroup(int,int); };
extern "C" short selectionGroups[][5];
int Selections::FindGroup(int first,int second)
{
    for (auto* group=selectionGroups;(*group)[0]!=-1;++group) {
        int id=(*group)[0];
        if (id!=first && id!=second) continue;
        for (int i=1;i<=4;++i) {
            int member=(*group)[i];
            if (member!=-1 && stateFlags[member]!=2) return id;
        }
    }
    return -1;
}
