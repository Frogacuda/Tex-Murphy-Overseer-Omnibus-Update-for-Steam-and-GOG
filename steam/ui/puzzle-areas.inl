#pragma pack(push, 1)
struct CropArea {
    char prefix[0x101];
    Canvas* display;
    char gap[0x57c-0x105];
    Canvas* saved;
    Rect box;
    int x, y;
};
struct MapView : CropArea { void Paint(); };
struct CropWindow : CropArea { void Paint(); };

struct SnapPanel {
    struct Operations {
        void* prefix[0x5c/4];
        void (__thiscall* drag)(SnapPanel*, int, int);
        void* gap[(0xe0-0x60)/4];
        void (__thiscall* prepare)(SnapPanel*, AnchoredArea*);
    } *ops;
    char prefix[0x10d-4];
    int x, y, tolerance;
    char gap[0x544-0x119];
    AnchoredArea* tile;
    void Place();
};

struct TileDrag {
    char prefix[0x14];
    int left, top;
    char gap[0x544-0x1c];
    AnchoredArea* tile;
    char rest[0x120f-0x548];
    unsigned x, y, offsetX, offsetY;
    unsigned char active;
    void start(int, int);
};

struct WallBoard {
    char prefix[0x119];
    int count;
    char gap[0x548-0x11d];
    AnchoredArea tiles[55];
    char reserved[0x120b-0x548-55*58];
    unsigned char cells[256][3];
    void update(AnchoredArea*,int);
    void refresh();
};

struct PressFrames {
    char prefix[0x8c];
    void* frame;
    void Animate(char*);
};
struct DialEvent {
    PressFrames* button;
    char gap[24];
    int id;
    char tail[8];
    unsigned flags;
};
struct DialPanel {
    char prefix[0x139];
    struct Digit { void* image; unsigned reserved; } digits[10];
    char gap[0x4db-0x139-80];
    unsigned char sequence[9];
    int position;
    void DrawDigit(DialEvent*);
};

struct ChoiceControl {
    char prefix[4];
    int active;
    char gap[0x2c-8];
    unsigned char flags;
    char tail[0x90-0x2d];
    int kind;
    void reset(int);
    void UpdateState(int);
};

struct SavedClip {
    struct Player {
        struct Operations {
            void* prefix[2];
            void (__thiscall* refresh)(Player*);
        }* ops;
        char gap[6];
        unsigned short length;
        char tail[0x88-12];
        int position;
    };
    unsigned char active, saved;
    char prefix[0x23-2];
    Player* player;
    int Save(int);
    int advance(int);
};
#pragma pack(pop)

void MapView::Paint()
{
    if (span(box.left, box.right) <= 1) return;
    Rect area;
    int a = int(unsigned(box.left) + x), b = int(unsigned(box.right) + x);
    int c = int(unsigned(box.top) + y), d = int(unsigned(box.bottom) + y);
    area.left = a < b ? a : b;
    area.right = a < b ? b : a;
    area.top = c < d ? c : d;
    area.bottom = c < d ? d : c;
    reinterpret_cast<PaintTarget*>(saved)->copy(0, 0, display, area);
}

void CropWindow::Paint()
{
    if (span(box.left, box.right) > 1)
        reinterpret_cast<PaintTarget*>(display)->copy(x, y, saved, box);
}

void SnapPanel::Place()
{
    if (!tile) return;
    if (tile->flags & 2) ops->prepare(this, tile);
    if (tile->orientation && !(tile->flags & 4)) return;
    int ax, ay;
    reinterpret_cast<AreaLayout*>(this)->anchor(tile, &ax, &ay);
    const unsigned dx = unsigned(tile->x) - ax, dy = unsigned(tile->y) - ay;
    if (int(dx < 0x80000000u ? dx : 0u-dx) <= tolerance &&
        int(dy < 0x80000000u ? dy : 0u-dy) <= tolerance)
        ops->drag(this, int(x+dx), int(y+dy));
}

void TileDrag::start(int px, int py)
{
    active = 0;
    reinterpret_cast<InputWindow*>(this)->forward(px, py);
    if (tile) {
        x = unsigned(px) - left;
        y = unsigned(py) - top;
        offsetX = unsigned(tile->bounds.left) + 8 - x;
        offsetY = unsigned(tile->bounds.top) + 8 - y;
    }
}

void WallBoard::refresh()
{
    for (auto& cell : cells) cell[2] &= 0xf0;
    for (int i=0; i<count; ++i) update(tiles+i, i);
}

void DialPanel::DrawDigit(DialEvent* event)
{
    auto* button = event->button;
    char flags = char(event->flags);
    if (event->id >= 2200 && event->id <= 2202 && (event->flags & 4)) {
        int digit = sequence[position + (event->id - 2200)] - '0' + 1;
        if (digit >= 10) digit = 0;
        button->frame = digits[digit].image;
        reinterpret_cast<ChoiceActions*>(this)->playSound(0, 0);
    }
    button->Animate(&flags);
    event->flags = static_cast<unsigned char>(flags);
}

void ChoiceControl::UpdateState(int enabled)
{
    if (!enabled) active = 0;
    if ((kind == 5 || kind == 6) && !(flags & 8)) reset(0);
}

int SavedClip::advance(int frame)
{
    if (!active) return 0;
    if (!saved) Save(0);
    if (player->length <= player->position) return 0;
    reinterpret_cast<PanelValue*>(player)->set(frame);
    player->ops->refresh(player);
    return 1;
}
