// Rectangle endpoints are inclusive. Keep arithmetic in the unsigned
// domain for coordinates whose difference would overflow a signed int.
static __forceinline int span(int first, int last)
{
    return int(IntegerMagnitude(int(unsigned(last) - unsigned(first))) + 1);
}

void Window::ChangePosition(int x, int y)
{
    int width = span(bounds.left, bounds.right);
    int height = span(bounds.top, bounds.bottom);
    bounds.left = x;
    bounds.top = y;
    bounds.right = int(unsigned(x) + width - 1);
    bounds.bottom = int(unsigned(y) + height - 1);
}

struct HoverWindow : Window {
    char reserved[0x14];
    int inside;

    int track(int x, int y);
};

int HoverWindow::track(int x, int y)
{
    int hit = Window::OnHitTest(x, y);
    if (!hit) inside = 0;
    else if (!inside) inside = 1;
    return hit;
}

struct ScrollHit {
    char reserved[20];
    Rect bounds;
    char gap[8];
    unsigned flags;
    char gap2[96];
    int state;
    char gap3[16];
    int start, end;
    int Part(int x, int y);
};

int ScrollHit::Part(int x, int y)
{
    enum { outside, leftArrow, rightArrow, thumb, pageLeft, pageRight };
    if (x < bounds.left - 5 || x > bounds.right + 5 ||
        y < bounds.top - 5 || y > bounds.bottom + 5) return outside;
    if (state == thumb) return thumb;
    int height = span(bounds.top, bounds.bottom);
    if (x <= bounds.left + height - 2) return leftArrow;
    bool disabled = (flags & 512) != 0;
    if (x < start) return disabled ? outside : pageLeft;
    if (x <= end) return disabled ? outside : thumb;
    if (x < bounds.right - height + 2) return disabled ? outside : pageRight;
    return rightArrow;
}

#pragma pack(push, 1)
struct AnchoredArea {
    int id;
    char reserved[4];
    Rect bounds;
    int x, y;
    unsigned char index, snapBlocked;
    unsigned char reserved22, reserved23, scale;
    unsigned char flags;
    char tail[20];
};
#pragma pack(pop)
static_assert(sizeof(AnchoredArea) == 58);

struct AreaLayout {
    void anchor(AnchoredArea* area, int* x, int* y);
};

void AreaLayout::anchor(AnchoredArea* area, int* x, int* y)
{
    const Rect& box = area->bounds;
    unsigned flags = area->flags;
    if (flags & 8) *y = box.bottom;
    else if (flags & 16) *y = box.top + span(box.top, box.bottom) / 2;
    else *y = box.top;
    *x = box.left;
    if (flags & 32) *x += span(box.left, box.right) / 2;
}

struct PairGroup {
    RetailPair points[4];
    PairGroup(short* values);
    PairGroup(const PairGroup* source);
};

PairGroup::PairGroup(short* values)
{
    for (auto& point : points) {
        point.first = *values++;
        point.second = *values++;
    }
}

struct BitView {
    char reserved[0x44];
    unsigned* data;
    unsigned* get(unsigned* result, unsigned index);
};

unsigned* BitView::get(unsigned* result, unsigned index)
{
    *result = readPackedBit(data, index);
    return result;
}

int Window::Height() { return span(bounds.top, bounds.bottom); }
int Window::Width() { return span(bounds.left, bounds.right); }
