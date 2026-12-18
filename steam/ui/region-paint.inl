static __forceinline PaintManager* paintManager()
{
    return reinterpret_cast<PaintManager*>(windowManager);
}

#pragma pack(push, 1)
struct ScoreDrawing {
    unsigned char prefix[0x14];
    int x, y;
    unsigned char gap[0x101 - 0x1c];
    Canvas* image;

    __forceinline void redraw(int left, int top, int right, int bottom, bool clear, int present)
    {
        if (clear) {
            enableDrawingKey(image);
            unsigned black;
            image->operations->color(image, &black, 0, 0, 0);
            image->rectangle(left, top, right, bottom);
        }
        if (present) {
            Rect area;
            area.left = left;
            area.top = top;
            area.right = right;
            area.bottom = bottom;
            paintManager()->start(nullptr)->copy(x + left, y + top, image, area);
            paintManager()->finish();
        }
    }
    void clearBody(int);
    void clearScore(int);
    void clearTitle(int);
    void copyStrip(int);
};

void ScoreDrawing::clearBody(int show) { redraw(73, 139, 598, 426, true, show); }
void ScoreDrawing::clearScore(int show) { redraw(540, 92, 623, 111, true, show); }
void ScoreDrawing::clearTitle(int show) { redraw(185, 73, 521, 109, true, show); }
void ScoreDrawing::copyStrip(int show) { redraw(34, 144, 52, 426, false, show); }

struct RegionStamp {
    unsigned char prefix[0x101];
    PaintTarget* target;
    unsigned char gap[0x4db - 0x105];
    Canvas* source;
    void paint();
};

void RegionStamp::paint()
{
    Rect r;
    r.left = region569640.left;
    r.top = region569640.top;
    r.right = region569640.right;
    r.bottom = region569640.bottom;
    target->copy(311, 162, source, r);
}

struct ChartSprite {
    unsigned reserved;
    int x, y;
    unsigned char gap[0x34 - 12];
    Rect bounds;
};
struct ChartBlit {
    unsigned char reserved[0x101];
    Canvas* source;
    PaintTarget* target;
    void draw(ChartSprite*);
};

void ChartBlit::draw(ChartSprite* sprite)
{
    int x = sprite->x, y = sprite->y;
    int a = int(unsigned(sprite->bounds.left) + x), b = int(unsigned(sprite->bounds.right) + x);
    int c = int(unsigned(sprite->bounds.top) + y), d = int(unsigned(sprite->bounds.bottom) + y);
    Rect area;
    area.left = a < b ? a : b;
    area.right = a < b ? b : a;
    area.top = c < d ? c : d;
    area.bottom = c < d ? d : c;
    target->copy(x, y, source, area);
}

struct KeyedTarget {
    Canvas::Operations* operations;
    unsigned char reserved[0x5e - 4];
    unsigned short flags;
    unsigned char gap[0xd4 - 0x60];
    unsigned key;
};

// The two panels queue the same inclusive rectangles at different offsets.
template<int sourceOffset, int countOffset>
struct PanelRegions {
    unsigned char reserved[0x14];
    int x, y;
    unsigned char gap[sourceOffset - 0x1c];
    Canvas* source;
    unsigned char tail[countOffset - sourceOffset - 4];
    int count;
    __forceinline void flush()
    {
        if (!count) return;
        auto destination = paintManager()->start(nullptr);
        auto target = reinterpret_cast<KeyedTarget*>(destination);
        auto canvas = reinterpret_cast<Canvas*>(destination);
        unsigned color;
        target->key = *target->operations->color(canvas, &color, 252, 0, 252);
        target->flags |= 8;
        canvas->rasterMode((target->flags >> 4) & 15, -1);
        const auto* regions = reinterpret_cast<const Rect*>(&count + 1);
        for (int i = 0; i < count; ++i) {
            const auto& area = regions[i];
            destination->copy(x + area.left, y + area.top, source, area);
        }
        paintManager()->finish();
        count = 0;
    }
};
struct PuzzleRegions : PanelRegions<0x101, 0x256> { void paint(); };
struct InventoryRegions : PanelRegions<0x105, 0x131> { void paint(); };
void PuzzleRegions::paint() { flush(); }
void InventoryRegions::paint() { flush(); }
#pragma pack(pop)
