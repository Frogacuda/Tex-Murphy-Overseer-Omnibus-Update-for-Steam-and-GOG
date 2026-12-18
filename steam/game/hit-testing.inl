struct NameValue { const char* name; int value; };
struct NameLookup { int find(const char*, const NameValue*, int); };

int NameLookup::find(const char* name, const NameValue* entry, int fallback)
{
    for (; entry->name; ++entry)
        if (!compareMember(name, entry->name)) return entry->value;
    return fallback;
}

#pragma pack(push, 1)
struct ActorLink {
    int state;
    char gap[0x69 - 4];
    ActorLink* next;
};
struct SceneObjectList {
    char prefix[0x1e9];
    int running;
    char gap[0x7a5 - 0x1ed];
    ActorLink* first;
    void tick(ActorLink*);
    void update();
};

struct QuadSelection {
    char prefix[12];
    Quad* shapes[5];
    int current, pending;
    int pick(int, int);
};
struct HitWindow {
    char prefix[0x14];
    unsigned left, top;
    char gap[0xa1 - 0x1c];
    Quad* shape;
    int inside(int, int);
    int Hit(int, int);
};
struct ImageExtent {
    char prefix[12];
    float aspect, width, reserved, centerX, centerY;
    void bounds(int*, int*, int*, int*);
};
struct LinkedPicture {
    char prefix[2];
    unsigned char borrowed;
    char gap[0x2b - 3];
    CursorImage* image;
    void clear();
    void release();
};
struct SceneHighlight {
    char prefix[0x196];
    void* font;
    char gap[0x1bd - 0x19a];
    TextWindow* window;
    char gap2[0x4db - 0x1c1];
    int mode;
    char gap3[0x510 - 0x4df];
    int label;
    void drawLabel(TextWindow*, int, void*, unsigned char*, int);
    void Draw();
};
#pragma pack(pop)

void SceneObjectList::update()
{
    if (!running) return;
    for (auto* actor = first; actor; actor = actor->next)
        if (actor->state == 1) tick(actor);
}

int QuadSelection::pick(int x, int y)
{
    for (int i = 0; i < 5; ++i) {
        if (!shapes[i]->contains(x, y)) continue;
        if (current == i) return -1;
        pending = i;
        return i;
    }
    return -1;
}

int HitWindow::Hit(int x, int y)
{
    // Preserve the second window test after a miss when a shape is present.
    if (shape && inside(x, y)) return shape->contains(x - left, y - top);
    return inside(x, y);
}

void ImageExtent::bounds(int* left, int* top, int* w, int* h)
{
    int pixels = int(static_cast<__int64>(width));
    int x = unsigned(static_cast<__int64>(centerX)) - pixels / 2;
    int rows = int(static_cast<__int64>(double(aspect) * width));
    int y = unsigned(static_cast<__int64>(centerY)) - rows / 2;
    *left = x;
    *top = y;
    *w = pixels;
    *h = rows;
}

void LinkedPicture::release()
{
    clear();
    if (image && !borrowed) image->dispose(1);
}

void SceneHighlight::Draw()
{
    reinterpret_cast<FocusActions*>(this)->restoreFocus();
    if (!mode && label >= 0) {
        unsigned char ink[] = { 0, 0, 255 };
        drawLabel(window, label, font, ink, 0);
    }
}
