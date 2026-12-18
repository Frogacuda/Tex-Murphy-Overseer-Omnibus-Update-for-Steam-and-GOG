extern "C" {
    void* copyAnimation(void*, const void*, int, unsigned);
    extern unsigned long spriteDefaults[10];
    extern unsigned char spriteTail[5];
    extern int cursorEnabled;
}

void Entry::Paint()
{
    if (!visible()) return;
    auto* manager = reinterpret_cast<PaintManager*>(windowManager);
    auto* target = reinterpret_cast<Canvas*>(manager->start(this));
    target->blit(leftEdge(), topEdge(), reinterpret_cast<Canvas*>(reserved));
    cursorVisible = 0;
    manager->finish();
}

int Entry::prefixWidth(int index)
{
    if (index > length) return 0;
    char* text = const_cast<char*>(GetText());
    char saved = text[index];
    text[index] = 0;
    auto* fields = reinterpret_cast<AAFont**>(windowManager->Screen());
    int width = fields[0x68/4]->measure(text);
    text[index] = saved;
    return width;
}

extern "C" void readDrawingKey()
{
    auto* manager = reinterpret_cast<PaintManager*>(windowManager);
    auto* canvas = reinterpret_cast<Canvas*>(manager->start(windowManager->Root()));
    unsigned ignored;
    canvas->operations->color(canvas, &ignored, 255, 0, 255);
    drawingKey = reinterpret_cast<unsigned*>(canvas)[0x90/4];
    manager->finish();
}

static __forceinline void setFrameSequence(signed char* frames, const signed char* source)
{
    if (source) {
        copyAnimation(frames, source, -1, 20);
        frames[19] = -1;
    } else {
        frames[0] = -1;
    }
}

void Button::SetAnim(signed char* source)
{
    setFrameSequence(sequence, source);
}

MouseCursor::MouseCursor(Canvas* source, int count, int x, int y, int w, int h)
    : image(nullptr), current(0), owner(0)
{
    if (count > 0) {
        unsigned key;
        auto* color = source->operations->color(source, &key, 252, 0, 252);
        loadFrames(source, count, x, y, w, h, *color);
    } else {
        image = reinterpret_cast<CursorImage*>(source);
    }
}

Font::~Font()
{
    if (secondary) secondary->dispose(1);
    if (primary) primary->dispose(1);
    if (reserved321) releaseStorage(reserved321);
}

void Quad::drawTranslated(int dx, int dy)
{
    for (auto& point : points) { point.x += dx; point.y += dy; }
    rebuild();
    for (auto& point : points) { point.x -= dx; point.y -= dy; }
}

struct PuzzleBits {
    unsigned char prefix[0x11c];
    int slot;
    unsigned char bits[16];
    void Mark(int);
    void update(int,int,int);
};

void PuzzleBits::Mark(int index)
{
    bits[index / 8] |= static_cast<unsigned char>(1u << (unsigned(index % 8) & 31));
    playerServices.storeBits(slot, bits);
}

#pragma pack(push, 1)
struct SpriteEntry {
    unsigned char prefix[0x32];
    SpriteEntry* next;
};
struct SpriteList {
    unsigned char prefix[0x10a0];
    SpriteEntry* head;
    unsigned char gap[0x120b - 0x10a4];
    unsigned long defaults[10];
    unsigned char tail[5];
    void Reset(SpriteEntry*);
    void resetEntry(SpriteEntry*);
};
#pragma pack(pop)

void SpriteList::Reset(SpriteEntry* except)
{
    __movsd(defaults, spriteDefaults, 10);
    __movsb(tail, spriteTail, 5);
    for (auto* entry = head; entry; entry = entry->next)
        if (entry != except) resetEntry(entry);
}

void __stdcall CursorTimer(unsigned, unsigned, unsigned long, unsigned long, unsigned long)
{
    if (windowManager && windowManager->pointer()->cursorType() == 0x82 && cursorEnabled)
        windowManager->pointer()->advanceFrame();
}

extern "C" float edgeZero;
int Quad::Contains(int x,int y)
{
    // Horizontal edges predict y from x. Vertical edges predict x from y.
    // A point on any edge is inside.
    float top=slope[0]*x+intercept[0]-y;
    float right=slope[1]*y+intercept[1]-x;
    float bottom=slope[2]*x+intercept[2]-y;
    float left=slope[3]*y+intercept[3]-x;
    return top<=edgeZero && bottom>=edgeZero && right>=edgeZero && left<=edgeZero;
}

void Button::SetupGraphic(int count, signed char* source, int interval, int order, int width, int height)
{
    frames = count;
    frameOrder = order;
    columns = width;
    rows = height;
    if (!width && !height) {
        columns = order ? count : 1;
        rows = order ? 1 : count;
    }
    delay = interval;
    setFrameSequence(sequence, source);
    if (source) {
        animateDownUp = 1;
        drawOnMove = 0;
    }
}

void Quad::rebuild()
{
    // Alternate y(x) and x(y) so near-vertical sides stay well conditioned.
    for (int i=0; i<4; ++i) {
        const auto &a = points[i], &b = points[(i+1)%4];
        int u = int(i&1 ? a.y : a.x);
        int v = int(i&1 ? a.x : a.y);
        int du = int(i&1 ? b.y : b.x)-u;
        int dv = int(i&1 ? b.x : b.y)-v;
        degenerate[i] = du == 0;
        if (!du) {
            slope[i] = 0;
            intercept[i] = float(v);
        } else {
            slope[i] = float(double(dv)/du);
            intercept[i] = float(v-double(slope[i])*u);
        }
    }
}
