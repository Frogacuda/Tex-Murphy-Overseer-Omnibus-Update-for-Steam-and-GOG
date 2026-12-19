// The recovered Canvas constructors read dimensions, byte stride and depth
// from their stack-local descriptor. The two surfaces share the same layout.
using Pixels = std::vector<Pixel>;
METHOD BeginCanvas(P canvas, void *, P)
try
{
    auto surface = at<Pixels *>(canvas, 0x7c);
    auto shared = at<unsigned *>(canvas, 4);
    if (surface && shared && shared[0])
    {
        if (!shared[1])
            at<Pixel *>(canvas, 0x44) = surface->data();
        ++shared[1];
    }
    return 1;
}
OV_FAILURE(E_FAIL)
METHOD EndCanvas(P canvas, void *, P)
try
{
    auto shared = at<unsigned *>(canvas, 4);
    if (shared && shared[1])
        --shared[1];
    return 0;
}
OV_FAILURE(E_FAIL)
METHOD BindCanvas(P v)
try
{
    if (!display || display->video != v)
        return E_FAIL;
    at<Pixels *>(v, 12) = &display->primary;
    at<Pixels *>(v, 20) = &display->back;
    at<Pixel *>(v, 0x1a9e) = display->primary.data();
    at<Pixel *>(v, 0x1aa2) = display->back.data();
    return S_OK;
}
OV_FAILURE(E_FAIL)
METHOD ReleaseCanvas(P v)
try
{
    if (display && display->video == v)
    {
        auto window = display->window;
        if (window && IsWindow(window))
            DestroyWindow(window);
        detach();
    }
    at<P>(v, 12) = at<P>(v, 20) = at<P>(v, 0x1a9e) = at<P>(v, 0x1aa2) = nullptr;
    at<HWND>(v, 0) = nullptr;
    return 0;
}
OV_FAILURE(0)
METHOD Video(P v, void *, HWND window, void *, int, unsigned, unsigned mode)
try
{
    report("video start");
    detach();
    at<HWND>(v, 0) = window;
    at<unsigned>(v, 0x1ac6) = 8;
    at<unsigned>(v, 0x1ace) = mode;
    return 0;
}
OV_FAILURE(E_FAIL)
extern "C" void __fastcall ExamineLayout(P dialog, P canvas)
try
{
    int x = (raster::state(canvas).width - 640) / 2, y = (raster::state(canvas).height - 480) / 2;
    at<int>(dialog, 0x272) = x;
    at<int>(dialog, 0x276) = y;
    report("examination origin %d,%d", x, y);
}
OV_FAILURE_VOID
