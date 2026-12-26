// A view shares pixels and row offsets. Only its clipping and drawing
// state are private. Mark the borrowed storage on the copy alone.
extern "C" P __fastcall CloneCanvasView(P self, void *)
{
    using raster::Region;
    P view = views::dispatch<P>(self, 0x1c, 0, 0);
    if (!view) return nullptr;
    pictureFiles::release(at<P>(view, 0x44));
    pictureFiles::release(at<P>(view, 0x48));
    std::memcpy(view, self, 0xf8);
    at<unsigned>(view, 0x40) |= 15;
    Region bounds{0, 0, at<int>(view, 8) - 1, at<int>(view, 12) - 1};
    Region clip{};
    clip = intersectInclusive(at<Region>(view, 0x30), bounds);
    at<Region>(view, 0x30) = clip;
    bounds = intersectInclusive(at<Region>(view, 0x20), clip);
    at<Region>(view, 0x20) = bounds;
    if (at<P>(self, 0x7c)) {
        game<void(__cdecl *)(P)>(0x4ad602)(view + 0x44);
        game<void(__cdecl *)(P)>(0x4ad76f)(view + 0x7c);
    }
    return view;
}

namespace pointerView {
constexpr unsigned period = 50;
void discard(P &image)
{
    if (!image) return;
    views::invoke(0x4e2310, image);
    pictureFiles::release(image);
    image = nullptr;
}
}

extern "C" P __fastcall InitPointerView(P self, void *, P canvas)
{
    using namespace pointerView;
    at<raster::Region>(self, 0x24) = {};
    views::invoke(0x4e22dc, self + 0x38, GetCursor());
    at<int>(self, 8) = at<int>(self, 0x34) = 1;
    at<P>(self, 0x20) = CloneCanvasView(canvas, nullptr);
    std::memset(self + 12, 0, 20);
    views::invoke(0x4d50ca, self);
    at<int>(self, 0x38) = 0x81;
    std::memset(self + 0x174, 0, 16);
    at<P>(self, 0) = at<P>(self, 4) = nullptr;
    at<int>(self, 0x18c) = 1;
    self[0x190] = 0;
    auto &timer = *game<UINT *>(0x55eac0);
    timer = 0;
    TIMECAPS caps{};
    if (timeGetDevCaps(&caps, sizeof(caps)) == TIMERR_NOERROR && caps.wPeriodMin <= 8) {
        timeBeginPeriod(period);
        timer = timeSetEvent(period, 10, game<LPTIMECALLBACK>(0x4d5b9f), 0,
                             TIME_PERIODIC | TIME_KILL_SYNCHRONOUS);
        if (!timer) timeEndPeriod(period);
    }
    return self;
}

extern "C" void __fastcall ClosePointerView(P self, void *)
{
    auto &timer = *game<UINT *>(0x55eac0);
    if (timer) {
        timeKillEvent(timer);
        timer = 0;
        timeEndPeriod(pointerView::period);
    }
    puzzle::dispose(at<P>(self, 0x20));
    puzzle::dispose(at<P>(self, 0x174));
    pointerView::discard(at<P>(self, 0));
    pointerView::discard(at<P>(self, 4));
    Confine(nullptr);
    views::invoke(0x4e2310, self + 0x38);
}

extern "C" void __fastcall SelectPointerStyle(P self, void *, int style)
{
    using views::invoke;
    at<int>(self, 0x1c) = 1;
    int &releaseAlternate = at<int>(self, 0x18c);
    if (unsigned(style) < 5) {
        static constexpr int systemIds[]{32512, 32514, 32645, 32642, 32644};
        invoke(0x4d2039, self, LoadCursorA(nullptr, MAKEINTRESOURCEA(systemIds[style])));
    } else if (style == 5 || style == 6) {
        if (style == 6) releaseAlternate = 0;
        P &image = at<P>(self, style == 5 ? 0 : 4);
        if (!image) {
            P storage = views::allocate(0x13c);
            if (storage) image = invoke<P>(0x4e17bc, storage, style, self[0x190] ? self + 0x190 : nullptr);
            if (image && !at<int>(image, 0x24)) pointerView::discard(image);
        }
        if (image) invoke(0x4d0ab6, self, image);
    } else {
        releaseAlternate = 0;
    }
    if (at<P>(self, 4) && releaseAlternate) {
        pointerView::discard(at<P>(self, 4));
        releaseAlternate = 1;
    }
    at<int>(self, 0x1c) = 0;
}

extern "C" void __fastcall DrawPointerFrame(P self, void *, P canvas, int x, int y)
{
    if (!at<int>(self, 0x24)) return;
    int width = at<int>(self, 0x18), height = at<int>(self, 0x1c);
    if (width <= 0 || height <= 0) return;
    int left = abs(at<int>(self, 0x138) * width);
    Pixel oldKey = raster::state(canvas).key;
    unsigned char oldMask = canvas[0x5e] & 8;
    actionIcons::keyed(canvas);
    CopyCanvasRegion(canvas, nullptr, x - at<int>(self, 0x10), y - at<int>(self, 0x14),
                     at<P>(self, 12), {left, 0, left + width - 1, height - 1});
    canvas[0x5e] = (canvas[0x5e] & 0xf7) | oldMask;
    SelectCanvasRaster(canvas, nullptr, canvas[0x5e] >> 4, -1);
    raster::state(canvas).key = oldKey;
}
