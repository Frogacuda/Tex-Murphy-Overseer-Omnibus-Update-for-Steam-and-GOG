namespace windowService {
using raster::Region;
using views::invoke;

void initColors(P screen)
{
    // Control colors are three-byte records. The two gradient stops
    // are the background scaled to 125% and 75%, rounded down.
    static constexpr unsigned char colors[][3]{
        {85,107,117}, {151,170,163}, {37,44,36}, {255,255,255},
        {0,0,0}, {172,172,172}, {0,0,0}, {0,255,255},
        {85,107,117}, {56,56,56}, {85,107,117}, {0,255,255},
        {1,1,1}, {106,133,146}, {63,80,87}, {0,255,255}
    };
    std::memcpy(game<P>(0x594018), colors, sizeof(colors));
    auto select = [screen](unsigned address, unsigned color) {
        Pixel pixel{};
        views::dispatch<Pixel *>(screen, 0x2c, &pixel, color);
        *game<Pixel *>(address) = at<Pixel>(screen, 0x90);
    };
    select(0x594064, 0x64c8ff);
    select(0x594010, 0x00afff);
    select(0x594050, 0x0064a5);
    select(0x594058, 0x000000);
    select(0x59404c, 0x040404);
    select(0x59405c, 0xff0000);
    select(0x594048, 0x00ff00);
    select(0x594054, 0x0000ff);
    select(0x594060, 0x00ffff);
    select(0x594004, 0xff00ff);
    select(0x59400c, 0xffff00);
    select(0x594008, 0xffffff);
}
}

extern "C" P __fastcall InitWindowService(P self, void *, P screen, P secondary)
{
    using namespace windowService;
    at<int>(self, 0x9c) = 0;
    at<P>(self, 4) = at<P>(self, 0x1c) = at<P>(self, 0x20) = nullptr;
    at<int>(self, 0xd0) = 1;
    int width = at<int>(screen, 8), height = at<int>(screen, 12);
    at<Region>(self, 0xc0) = {0, 0, width - 1, height - 1};
    at<int>(self, 0xb8) = width / 2;
    at<int>(self, 0xbc) = height / 2;
    // Offset 0x90 is reserved to preserve the WinMan layout.
    at<P>(self, 0x90) = nullptr;
    window_clock::slots() = {};
    P timers = views::allocate(8);
    if (timers) std::memset(timers, 0, 8);
    at<P>(self, 0x94) = timers;
    P pointer = views::allocate(0x294);
    at<P>(self, 0xd4) = pointer ? InitPointerView(pointer, nullptr, screen) : nullptr;
    at<int>(self, 0x24) = 0x6c;
    *game<int *>(0x594000) = 0;
    gameAbi::slot(gameSlot::windows) = self;
    *game<P>(0x55eaa4) = 1;
    at<P>(self, 0x1c) = screen;
    at<P>(self, 0x20) = secondary;
    for (int offset : {0xa4, 0xac, 0xa8, 0x98, 0xb0, 4, 8, 12, 16, 24})
        at<int>(self, offset) = 0;
    P root = views::allocate(0x84);
    if (root) {
        at<Region>(root, 0x14) = {};
        at<P>(root, 0) = game<P>(0x52a000);
        at<P>(root, 12) = nullptr;
        invoke(0x4bec1f, root, 0, 0, -1, -1, P{}, -1, 0);
        at<P>(self, 4) = root;
        views::dispatch(root, 0xa4);
    }
    at<int>(self, 0) = 0;
    initColors(screen);
    if (pointer) invoke(gameEntry::setCursor, self, 1);
    at<int>(self, 0xa0) = 0;
    return self;
}

extern "C" void __fastcall CloseWindowService(P self, void *)
{
    *game<P>(0x55eaa4) = 0;
    if (P timers = at<P>(self, 0x94)) {
        CancelWindowClock(timers, nullptr, nullptr, -1);
        pictureFiles::release(timers);
        at<P>(self, 0x94) = nullptr;
    }
    if (P pointer = at<P>(self, 0xd4)) {
        ClosePointerView(pointer, nullptr);
        pictureFiles::release(pointer);
    }
    puzzle::dispose(at<P>(self, 4), 0x9c);
    boardCanvas.detach(at<P>(self, 0x1c));
    puzzle::dispose(at<P>(self, 0x1c));
    gameAbi::slot(gameSlot::windows) = nullptr;
}

extern "C" P __fastcall StartWindowPaint(P self, void *, P window)
{
    using namespace windowService;
    P screen = at<P>(self, 0x1c);
    BeginCanvas(screen, nullptr, self + 0x24);
    invoke(0x4a3b7a, screen);
    Region root = at<Region>(at<P>(self, 4), 0x14), area, clip;
    if (window) {
        Region box = at<Region>(window, 0x14);
        area = intersectInclusive(box, root);
    } else {
        area = {0, 0, abs(root.right - root.left), abs(root.bottom - root.top)};
    }
    clip = intersectInclusive(area, at<Region>(screen, 0x30));
    at<Region>(screen, 0x20) = clip;
    SelectCanvasRaster(screen, nullptr, 0, -1);
    return screen;
}

extern "C" P __fastcall BeginWindowPaint(P self, void *, P window)
{
    HidePointerView(at<P>(self, 0xd4), nullptr, 1);
    return StartWindowPaint(self, nullptr, window);
}
