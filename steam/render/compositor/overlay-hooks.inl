extern "C" void __fastcall Painted(P cursor, P)
try
{
    game<void(__fastcall *)(P)>(gameEntry::showGamePointer)(cursor);
    if (!display)
        return;
    if (display->inFrame || display->busy || !display->window ||
        GetWindowThreadProcessId(display->window, nullptr) != GetCurrentThreadId())
        return;
    display->paintUI();
}
OV_FAILURE_VOID
// Game viewport setup (00469796) feeds both the projection and the
// original polygon picker. There is no second widescreen mouse transform.
extern "C" void __fastcall ViewSize(P, void *, int *x, int *y, int *width, int *height)
try
{
    *x = *y = 0;
    *width = display ? int(display->w) : 800;
    *height = display ? int(display->h) : 600;
}
OV_FAILURE_VOID
METHOD InventoryHit(P panel, void *, int x, int y)
try
{
    if (!display)
        return 0;
    auto state = at<int>(panel, 0x90);
    auto &d = *display;
    int extent = 223;
    return (state == 5 || state == 6) && x >= int(d.w) - extent && x < int(d.w) && y >= 0 && y < 136;
}
OV_FAILURE(-1)
static int captionCenter(int width)
{
    auto view = display ? display->view() : native::ViewSpace::adaptive(800,600);
    return view.centerX(width);
}
extern "C" P __fastcall Caption(P button, void *, int x, int y, int width, int height, P owner)
try
{
    return game<gameAbi::Method<P, int, int, int, int, P>>(0x49a940)(button, x, y, width, height, owner);
}
OV_FAILURE(nullptr)
extern "C" void __fastcall CaptionMove(P button, void *, int x, int y, int width, int height)
try
{
    // Window::placePanel takes the distance to the inclusive last pixel.
    game<gameAbi::Method<void, int, int, int, int>>(0x49b8be)(button, x, y, width-1, height-1);
}
OV_FAILURE_VOID
