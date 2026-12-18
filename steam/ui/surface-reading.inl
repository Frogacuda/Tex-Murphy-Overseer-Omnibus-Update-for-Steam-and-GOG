// Both the caption state and text list may borrow their child window.
struct OwnedChild {
    Window* child;
    int owned;
    void release();
};

void OwnedChild::release()
{
    if (owned && child) {
        child->Hide(1);
        delete child;
    }
}

void Window::Size(int x, int bottom, int moveRight)
{
    const int widthChange = moveRight ? x - bounds.right : bounds.left - x;
    const int heightChange = bottom - bounds.bottom;
    if (!widthChange && !heightChange) return;

    const int visible = rootWindow;
    if (visible) Hide(1);
    (moveRight ? bounds.right : bounds.left) = x;
    bounds.bottom = bottom;
    for (Window* child = firstChild; child; child = child->nextSibling)
        child->ParentSized(widthChange, heightChange);
    if (visible) Show();
}

#pragma pack(push, 1)
struct PanelMap {
    unsigned char reserved[0x120b];
    Canvas* canvas;
    int sample(int, int);
};
#pragma pack(pop)

int PanelMap::sample(int x, int y)
{
    unsigned color;
    canvas->operations->color(canvas, &color, 252, 0, 0);
    int index = canvas->operations->dispatch(canvas, x - 257, y - 43);
    return index < 0 ? 0 : index;
}

// The game passes a caller-owned result slot for the four-byte color.
struct SurfaceReader {
    struct Operations {
        void* reserved;
        unsigned* (__thiscall* read)(SurfaceReader*, unsigned*, int, int);
        void* reserved08[3];
        void (__thiscall* convert)(SurfaceReader*, unsigned*, unsigned);
    } *operations;
    unsigned reserved04[5];
    unsigned originX, originY;
    Rect clip;
    unsigned reserved30[5];
    void* pixels;
    unsigned reserved48;
    int penX, penY;

    __forceinline unsigned* sample(unsigned* result, int x, int y)
    {
        x += originX;
        y += originY;
        if (pixels && x >= clip.left && x <= clip.right && y >= clip.top && y <= clip.bottom) {
            unsigned raw;
            unsigned value = *operations->read(this, &raw, x, y);
            operations->convert(this, result, value);
        } else {
            *result = ~0u;
        }
        return result;
    }
    unsigned* atPen(unsigned*);
    unsigned* at(unsigned*, int, int);
};

unsigned* SurfaceReader::atPen(unsigned* result) { return sample(result, penX, penY); }
unsigned* SurfaceReader::at(unsigned* result, int x, int y) { return sample(result, x, y); }

struct CanvasProbe {
    unsigned reserved[2];
    int width, height, bits;
    unsigned char gap[0x90 - 0x14];
    unsigned clear;
    unsigned char padding[0xd4 - 0x94];
    unsigned key;

    __forceinline bool outside(int x, int y) const
    {
        return x < 0 || x >= width || y < 0 || y >= height;
    }
    __forceinline unsigned pixel(int x, int y)
    {
        unsigned value;
        return *reinterpret_cast<SurfaceReader*>(this)->at(&value, x, y);
    }
    int IsClear(int, int);
    int matchesIndex(int, int);
    int matchesDrawingKey(int, int);
};

// The generic canvas compares whole storage bytes including any unused
// high bits in the last byte. Indexed surfaces compare one byte only.
int CanvasProbe::IsClear(int x, int y)
{
    if (outside(x, y)) return -1;
    unsigned value = pixel(x, y);
    unsigned bytes = (bits + 7) >> 3;
    for (unsigned i = 0; i < bytes; ++i) {
        if (reinterpret_cast<unsigned char*>(&value)[i] !=
            reinterpret_cast<unsigned char*>(&clear)[i]) return 0;
    }
    return 1;
}

int CanvasProbe::matchesIndex(int x, int y)
{
    if (outside(x, y)) return -1;
    return ((pixel(x, y) ^ clear) & 255) == 0;
}

int CanvasProbe::matchesDrawingKey(int x, int y)
{
    if (outside(x, y)) return -1;
    return ((pixel(x, y) ^ key) & 255) == 0;
}
