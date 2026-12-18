extern "C" void __stosb(unsigned char*, unsigned char, unsigned);
#pragma intrinsic(__stosb)
struct PanelArt {
    CursorImage* layers[2];
    int reserved;
    void* buffers[5];
    char gap[0x14];
    int loaded;
    CursorImage* cover;
    void discard();
};

void PanelArt::discard()
{
    for (int i=4; i>=0; --i) freeGameObject(buffers[i]);
    if (layers[1]) layers[1]->dispose(1);
    if (layers[0]) layers[0]->dispose(1);
    if (cover) {
        cover->dispose(1);
        cover = nullptr;
    }
    loaded = 0;
}

struct ScoreDisplay {
    char prefix[0x124e];
    unsigned char line[15];
    char gap[0x1278-0x125d];
    RefreshPanel::Child* child;
    void resetLine();
};

void ScoreDisplay::resetLine()
{
    reinterpret_cast<RefreshPanel*>(this)->paint();
    child->operations->refresh(child);
    __stosb(line, ' ', 14);
    line[14] = 0;
    reinterpret_cast<ScorePanel*>(this)->Paint();
}

#pragma pack(push, 1)
struct Mosaic {
    struct Tile {
        char prefix[8];
        Rect bounds;
        char tail[34];
    };
    struct Operations {
        void* slots[0xb4/4];
        void (__thiscall* refresh)(Mosaic*);
        void* gap[11];
        void (__thiscall* prepare)(Mosaic*,Tile*);
    }* operations;
    char prefix[0x138];
    short positions[512];
    int count;
    char gap[8];
    Tile tiles[9];
    void Arrange();
};
#pragma pack(pop)
static_assert(sizeof(Mosaic::Tile) == 58);

void Mosaic::Arrange()
{
    // Tile IDs start at three. Destinations are packed signed x,y pairs.
    unsigned char order[] = {4,9,8,11,7,3,6,5,10};
    for (int i=0; i<count; ++i) {
        auto& tile = tiles[order[i]-3];
        operations->prepare(this, &tile);
        const int x = positions[i*2], y = positions[i*2+1];
        Rect& r = tile.bounds;
        r.right = int(unsigned(r.right) + x - r.left);
        r.bottom = int(unsigned(r.bottom) + y - r.top);
        r.left = x;
        r.top = y;
    }
    operations->refresh(this);
}
