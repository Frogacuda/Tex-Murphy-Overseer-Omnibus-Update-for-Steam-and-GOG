TGAImage::TGAImage(CursorImage* source)
    : pixels(nullptr), image(source), ownsPixels(0), ownsImage(0), flags(0), format(1) {}

TGAImage::~TGAImage()
{
    if (image && ownsImage) image->dispose(1);
    if (pixels && ownsPixels) releaseStorage(pixels);
}

void TGAImage::Load(char* path)
{
    if (format == 1) LoadText(path);
}

MouseCursor::MouseCursor() : kind(0), flags(0), image(nullptr), current(0), owner(0)
{
    __stosd(frames, 0, 65);
}

MouseCursor::MouseCursor(int id) : owner(0) { load(id); }

MouseCursor::~MouseCursor()
{
    if (kind == 2 && image) image->dispose(1);
}

struct DirectDrawSurface;
struct DirectDrawDevice;
class DDVideo {
    int reserved;
    DirectDrawDevice *root, *display;
    DirectDrawSurface* surface;
public:
    long GetSurface(DirectDrawSurface**);
    long GetRootDevice(DirectDrawDevice**);
    long GetDisplayDevice(DirectDrawDevice**);
};

long DDVideo::GetSurface(DirectDrawSurface** out)
{
    if (!out) return static_cast<long>(0x80070057);
    *out = surface;
    return 0;
}

class RasterClipMath {
public:
    char reserved[0x20];
    Rect clip;
    int Interpolate(int, int, int, int, int);
    int clipLine(int*,int*,int*,int*);
    __forceinline int outside(int x,int y) const
    {
        return (x<clip.left ? 1 : 0) | (x>clip.right ? 2 : 0) |
               (y<clip.top ? 4 : 0) | (y>clip.bottom ? 8 : 0);
    }
};

int RasterClipMath::Interpolate(int x, int left, int right, int a, int b)
{
    if (left == right) return a;
    // The choice of origin matters when the division truncates toward zero.
    if (left < x) {
        const int product = int((unsigned(x) - left) * (unsigned(b) - a));
        return int(unsigned(a) + product / int(unsigned(right) - left));
    }
    const int product = int((unsigned(x) - right) * (unsigned(a) - b));
    return int(unsigned(b) + product / int(unsigned(left) - right));
}

long DDVideo::GetRootDevice(DirectDrawDevice** out)
{
    if (!root) return static_cast<long>(0x800401f0);
    *out = root;
    return 0;
}

long DDVideo::GetDisplayDevice(DirectDrawDevice** out)
{
    if (!out) return static_cast<long>(0x80070057);
    if (!display) return static_cast<long>(0x800401f0);
    *out = display;
    return 0;
}

int RasterClipMath::clipLine(int* x1,int* x2,int* y1,int* y2)
{
    for (;;) {
        const int a=outside(*x1,*y1), b=outside(*x2,*y2);
        if (a&b) return 0;
        if (!(a|b)) return 1;
        // Keep each pass's original masks. Corner intersections use the
        // rounded endpoints from the horizontal coordinate adjustments.
        if (a&1) { *y1=Interpolate(clip.left,*x1,*x2,*y1,*y2); *x1=clip.left; }
        if (b&1) { *y2=Interpolate(clip.left,*x1,*x2,*y1,*y2); *x2=clip.left; }
        if (a&2) { *y1=Interpolate(clip.right,*x1,*x2,*y1,*y2); *x1=clip.right; }
        if (b&2) { *y2=Interpolate(clip.right,*x1,*x2,*y1,*y2); *x2=clip.right; }
        if (a&4) { *x1=Interpolate(clip.top,*y1,*y2,*x1,*x2); *y1=clip.top; }
        if (b&4) { *x2=Interpolate(clip.top,*y1,*y2,*x1,*x2); *y2=clip.top; }
        if (a&8) { *x1=Interpolate(clip.bottom,*y1,*y2,*x1,*x2); *y1=clip.bottom; }
        if (b&8) { *x2=Interpolate(clip.bottom,*y1,*y2,*x1,*x2); *y2=clip.bottom; }
    }
}
