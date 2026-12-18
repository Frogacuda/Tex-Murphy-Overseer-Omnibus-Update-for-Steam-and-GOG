// Surface access for the game's bitmap paths. The original dispatch tables
// select a format before calling these methods. Every specialization operates
// on the same byte layout, including the 32-bit palette entries.
struct FontPixel { unsigned char* address; };
struct RasterColor { unsigned value; };
struct BGR24 { unsigned char blue, green, red; };
struct PaletteRGB { unsigned char red, green, blue; };

template<int Depth>
class PixelSurface {
    static constexpr int stride = (Depth + 7) / 8;

    unsigned char reserved[0x14];
    int pitch;
    unsigned char reserved18[0x2c];
    unsigned char* pixels;
    const int* rowOffsets;
    unsigned char reserved4C[0x44];
    RasterColor ink;
    RasterColor* palette;
    unsigned char reserved98[0x30];
    int shifted;

    __forceinline unsigned pack(unsigned char r, unsigned char g, unsigned char b) const
    {
        if constexpr (Depth == 15)
            return ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
        else if constexpr (Depth == 16)
            return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
        else {
            const unsigned bgr = (r << 16) | (g << 8) | b;
            return Depth == 32 && shifted ? bgr << 8 : bgr;
        }
    }

public:
    FontPixel PixelAt(int x, int y) { return {pixels + rowOffsets[y] + x * stride}; }
    FontPixel Retreat(FontPixel p, int count) { return {p.address - count * stride}; }
    FontPixel Advance(FontPixel p, int count) { return {p.address + count * stride}; }
    FontPixel NextRow(FontPixel p, int advanced)
    {
        return {p.address + (pitch - advanced * stride)};
    }

    RasterColor ReadPixel(FontPixel p)
    {
        // Only read the addressed pixel, including at a packed 24-bit row end.
        const auto* bytes = p.address;
        unsigned value = bytes[0];
        if constexpr (stride > 1) value |= unsigned(bytes[1]) << 8;
        if constexpr (stride > 2) value |= unsigned(bytes[2]) << 16;
        if constexpr (stride > 3) value |= unsigned(bytes[3]) << 24;
        return {value};
    }

    void PaletteInk(unsigned char index)
    {
        if constexpr (Depth == 8) ink.value = index;
        else if constexpr (Depth <= 16) ink.value = palette[index].value & 0xffff;
        else {
            ink.value = palette[index].value & 0xffffff;
            if (Depth == 32 && shifted) ink.value <<= 8;
        }
    }

    PaletteRGB GetPaletteRGB(unsigned char index)
    {
        // Indexed surfaces hold RGB bytes. True-color palettes are converted
        // to the six-bit channel values used by the original palette API.
        if (Depth != 8 && !palette) return {};
        const unsigned c = palette[index].value;
        if constexpr (Depth == 8)
            return {Byte(c), Byte(c >> 8), Byte(c >> 16)};
        else if constexpr (Depth == 15)
            return {Byte((c >> 9) & 62), Byte((c >> 4) & 62), Byte((c << 1) & 62)};
        else if constexpr (Depth == 16)
            return {Byte((c >> 10) & 62), Byte((c >> 5) & 63), Byte((c << 1) & 62)};
        else return {Byte((c >> 18) & 63), Byte((c >> 10) & 63), Byte((c >> 2) & 63)};
    }

    RasterColor SetColor(BGR24 color);
    RasterColor SetComponents(int red, int green, int blue);
    void CopyPalette(RasterColor* colors, int start, unsigned count);
    void DrawLabel(char*, int);
private:
    using Byte = unsigned char;
};

// The indexed surface selects colors by a separate nearest-color search.
template<int Depth>
RasterColor PixelSurface<Depth>::SetColor(BGR24 color)
{
    ink.value = pack(color.red, color.green, color.blue);
    return ink;
}

template<int Depth>
RasterColor PixelSurface<Depth>::SetComponents(int red, int green, int blue)
{
    ink.value = pack(Byte(red), Byte(green), Byte(blue));
    return ink;
}

template<>
void PixelSurface<8>::CopyPalette(RasterColor* colors, int start, unsigned count)
{
    RasterColor* destination = palette + start;
    if (destination == colors) return;
    for (unsigned i = 0; i < count; ++i) destination[i] = colors[i];
}

template<> void PixelSurface<8>::DrawLabel(char*, int) {}

// Only instantiate operations with a migrated entry in methods.json.
template FontPixel PixelSurface<8>::PixelAt(int, int);
template FontPixel PixelSurface<8>::Retreat(FontPixel, int);
template FontPixel PixelSurface<8>::Advance(FontPixel, int);
template FontPixel PixelSurface<8>::NextRow(FontPixel, int);
template RasterColor PixelSurface<8>::ReadPixel(FontPixel);
template void PixelSurface<8>::PaletteInk(unsigned char);
template PaletteRGB PixelSurface<8>::GetPaletteRGB(unsigned char);
template FontPixel PixelSurface<15>::PixelAt(int, int);
template FontPixel PixelSurface<15>::Retreat(FontPixel, int);
template FontPixel PixelSurface<15>::Advance(FontPixel, int);
template FontPixel PixelSurface<15>::NextRow(FontPixel, int);
template RasterColor PixelSurface<15>::ReadPixel(FontPixel);
template void PixelSurface<15>::PaletteInk(unsigned char);
template PaletteRGB PixelSurface<15>::GetPaletteRGB(unsigned char);
template RasterColor PixelSurface<15>::SetColor(BGR24);
template RasterColor PixelSurface<15>::SetComponents(int, int, int);
template FontPixel PixelSurface<16>::PixelAt(int, int);
template FontPixel PixelSurface<16>::Retreat(FontPixel, int);
template FontPixel PixelSurface<16>::Advance(FontPixel, int);
template FontPixel PixelSurface<16>::NextRow(FontPixel, int);
template RasterColor PixelSurface<16>::ReadPixel(FontPixel);
template void PixelSurface<16>::PaletteInk(unsigned char);
template PaletteRGB PixelSurface<16>::GetPaletteRGB(unsigned char);
template RasterColor PixelSurface<16>::SetColor(BGR24);
template RasterColor PixelSurface<16>::SetComponents(int, int, int);
template FontPixel PixelSurface<24>::PixelAt(int, int);
template FontPixel PixelSurface<24>::Retreat(FontPixel, int);
template FontPixel PixelSurface<24>::Advance(FontPixel, int);
template FontPixel PixelSurface<24>::NextRow(FontPixel, int);
template RasterColor PixelSurface<24>::ReadPixel(FontPixel);
template void PixelSurface<24>::PaletteInk(unsigned char);
template PaletteRGB PixelSurface<24>::GetPaletteRGB(unsigned char);
template RasterColor PixelSurface<24>::SetColor(BGR24);
template RasterColor PixelSurface<24>::SetComponents(int, int, int);
template FontPixel PixelSurface<32>::PixelAt(int, int);
template FontPixel PixelSurface<32>::Retreat(FontPixel, int);
template FontPixel PixelSurface<32>::Advance(FontPixel, int);
template FontPixel PixelSurface<32>::NextRow(FontPixel, int);
template RasterColor PixelSurface<32>::ReadPixel(FontPixel);
template void PixelSurface<32>::PaletteInk(unsigned char);
template PaletteRGB PixelSurface<32>::GetPaletteRGB(unsigned char);
template RasterColor PixelSurface<32>::SetColor(BGR24);

#pragma pack(push, 1)
struct PathPoint { short x, y; };

struct PathActor {
    int reserved, x, y, level;
    unsigned char mode;
    char reserved11[4];
    int steps;
    char reserved19;
    int speed, cursor, last;
    PathPoint route[14];
    unsigned char moving, flags;
};

struct BitMap {
    char reserved[0x4db];
    int level;
    const unsigned char* pages[3];
    char reserved4eb;
    int waiting;
    char reserved4f0[0x51f - 0x4f0];
    PathPoint* history;
    int head;
    char reserved527[0x574 - 0x527];
    int targetX, targetY;
    void approach(PathActor*);
    void follow(PathActor*);
    unsigned char Pixel(int page, int x, int y);
    int step(int x, int y, int* page, unsigned char* cell);
};
#pragma pack(pop)

// Eight 3-bit puzzle cells occupy exactly three bytes. Read only those
// bytes, even at the bottom-right corner of the final page.
unsigned char BitMap::Pixel(int page, int x, int y)
{
    if (unsigned(x) >= 640 || unsigned(y) >= 480) return 0;
    const auto* group = pages[page == -1 ? 0 : page] + (y * 80 + x / 8) * 3;
    unsigned bits = group[0] | (group[1] << 8) | (group[2] << 16);
    return static_cast<unsigned char>((bits >> (3 * (x & 7))) & 7);
}

struct CaptionPalette {
    unsigned reserved;
    RasterColor colors[70];
    RasterColor GetColor(int index);
};
RasterColor CaptionPalette::GetColor(int index)
{
    return colors[index < 70 ? index : 0];
}

struct ColorTable {
    PaletteRGB black(unsigned);
};
PaletteRGB ColorTable::black(unsigned) { return {}; }

struct MaskSurface {
    char reserved[0x90];
    RasterColor ink;
    RasterColor fromColor(BGR24 color);
    RasterColor fromRgb(int red, int green, int blue);
};
RasterColor MaskSurface::fromColor(BGR24 color)
{
    ink.value = color.red > 77 && color.green > 153 && color.blue > 26;
    return ink;
}

RasterColor MaskSurface::fromRgb(int red, int green, int blue)
{
    ink.value = red > 77 && green > 153 && blue > 26;
    return ink;
}

// A page of -1 denotes the outside of the puzzle. Cells 6 and 7
// move between pages. Cell 5 permits crossing the outside boundary.
int BitMap::step(int x, int y, int* page, unsigned char* cell)
{
    if (unsigned(x) >= 640 || unsigned(y) >= 480) {
        *page = -1;
        return 1;
    }
    unsigned char next = Pixel(*page, x, y);
    if (*page == -1) {
        if (!next) return 1;
        if (next != 5) return 0;
        *page = 0;
        *cell = 5;
    } else if (!next || next == 4) {
        if (*cell != 5) return 0;
        *page = -1;
    } else if (next <= 3 || next == 5) {
        *cell = next;
    } else {
        if (next == 6 && *page < 2) ++*page;
        if (next == 7 && *page >= 0) --*page;
        *cell = Pixel(*page, x, y);
    }
    return 1;
}

struct RasterSurface {
    unsigned reserved[2];
    int width, height, bits;
    unsigned pitch, padding[2];
    struct Bounds { int left, top, right, bottom; } bounds, clip;
    unsigned gap;
    unsigned char* pixels;
    unsigned* rowOffsets;
    int rotate(unsigned char* scratch, int direction);
    int rotateWith(RasterSurface*, int);
    void resize(int, int);
};

void RasterSurface::resize(int w, int h)
{
    width = w;
    height = h;
    unsigned stride = unsigned(int(unsigned(bits) + 7) >> 3) * unsigned(w);
    for (int y = 0; y < h; ++y) rowOffsets[y] = unsigned(y) * stride;
    pitch = stride;
    // Normalize inclusive endpoints even for a zero-sized surface.
    int x = int(unsigned(w) - 1), y = int(unsigned(h) - 1);
    bounds = { x < 0 ? x : 0, y < 0 ? y : 0, x > 0 ? x : 0, y > 0 ? y : 0 };
    clip = bounds;
}

extern "C" void __movsb(unsigned char*, const unsigned char*, unsigned);
#pragma intrinsic(__movsb)

int RasterSurface::rotate(unsigned char* scratch, int direction)
{
    if (!pixels) return 0;
    const unsigned bytes = unsigned(int(unsigned(bits) + 7) >> 3);
    auto src = pixels;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            unsigned index = direction < 0 ? (width - 1 - x) * unsigned(height) + y
                                           : x * unsigned(height) + height - 1 - y;
            for (unsigned n = 0; n < bytes; ++n) scratch[index * bytes + n] = *src++;
        }
    }
    __movsb(pixels, scratch, width * unsigned(height) * bytes);
    resize(height, width);
    return direction;
}

// Try a short connection to the recorded path. A blocked diagonal can
// still be reached by moving on just one axis, horizontal first.
void BitMap::approach(PathActor* actor)
{
    int x = actor->x, y = actor->y;
    if (unsigned(targetX) - x + 8 > 16 || unsigned(targetY) - y + 8 > 16) return;
    int page = actor->level;
    auto cell = actor->mode;
    PathPoint path[12];
    int count = 0;
    while (x != targetX || y != targetY) {
        if (count == 12) return;
        int nx = x + (x < targetX) - (x > targetX);
        int ny = y + (y < targetY) - (y > targetY);
        if (step(nx, ny, &page, &cell)) {
            x = nx;
            y = ny;
        } else if (nx != x && step(nx, y, &page, &cell)) {
            x = nx;
        } else if (ny != y && step(x, ny, &page, &cell)) {
            y = ny;
        } else return;
        path[count++] = {short(x), short(y)};
    }
    if (page != level) return;

    // The final point is already in the ring. Consume earlier points
    // from the back of the actor's stack before joining the ring.
    actor->last = count > 1 ? count - 2 : -1;
    for (int i = 0; i <= actor->last; ++i) actor->route[i] = path[count - i - 2];
    actor->flags |= 8;
    actor->cursor = head ? head - 1 : 3999;
    if (actor->speed < 20000) actor->speed = 20000;
    if (!actor->moving) {
        waiting = int(unsigned(waiting) - 1);
        if (waiting < 0) waiting = 0;
        actor->moving = 1;
    }
}

void BitMap::follow(PathActor* actor)
{
    for (int i = 0; i < actor->steps; ++i) {
        PathPoint point;
        if (actor->last >= 0) {
            point = actor->route[actor->last--];
        } else {
            if (actor->cursor == head) break;
            point = history[actor->cursor];
            if (++actor->cursor == 4000) actor->cursor = 0;
        }
        int page = actor->level;
        auto cell = actor->mode;
        if (!step(point.x, point.y, &page, &cell) || page == -1) {
            actor->flags &= ~8;
            break;
        }
        actor->x = point.x;
        actor->y = point.y;
        actor->level = page;
        actor->mode = cell;
    }
}

int RasterSurface::rotateWith(RasterSurface* scratch, int direction)
{
    if (int(unsigned(scratch->width) * scratch->height) < int(unsigned(width) * height)) return 0;
    return rotate(scratch->pixels, direction);
}

struct PixelSurface8 {
    unsigned char prefix[0x70];
    int format;
    unsigned char gap[0x20];
    RasterColor* palette;
    int ColorDistance(const RasterColor*,int,int,int);
    unsigned char ClosestColor(int,int,int);
};

int PixelSurface8::ColorDistance(const RasterColor* entry,int r,int g,int b)
{
    unsigned color=entry->value;
    if (format==15 || format==16) {
        r-=((color>>(format-5))&31)*8;
        g-=format==15 ? ((color>>5)&31)*8 : ((color>>5)&63)*4;
        b-=(color&31)*8;
    } else {
        // The 18-bit table stores red first. Both true-color tables use BGR.
        r-=(color>>(format==18 ? 0 : 16))&255;
        g-=(color>>8)&255;
        b-=(color>>(format==18 ? 16 : 0))&255;
    }
    return r*r+g*g+b*b;
}

unsigned char PixelSurface8::ClosestColor(int r,int g,int b)
{
    unsigned char best=0;
    int distance=ColorDistance(palette,r,g,b);
    for (int i=1;i<256;++i) {
        int candidate=ColorDistance(palette+i,r,g,b);
        if (candidate<distance) {
            best=static_cast<unsigned char>(i);
            distance=candidate;
        }
    }
    return best;
}
