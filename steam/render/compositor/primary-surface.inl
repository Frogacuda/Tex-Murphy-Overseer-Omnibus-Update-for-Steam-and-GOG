extern "C" unsigned __cdecl Caps(void *)
try
{
    *game<int *>(0x53ea04) = 1;
    return 3;
}
OV_FAILURE(0)
// The game checks these flags on transitions. DXGI owns the window.
METHOD CanvasMode(P v, void *, unsigned flags)
try
{
    if (!v || !at<HWND>(v, 0))
        return E_UNEXPECTED;
    at<unsigned>(v, 0x1ac6) = flags;
    at<int>(v, 0x34) = 0;
    return S_OK;
}
OV_FAILURE(E_FAIL)
METHOD CanvasActivate(P v, void *, unsigned flags, HWND)
try
{
    return CanvasMode(v, nullptr, flags);
}
OV_FAILURE(E_FAIL)
METHOD Mode(P v, void *, int w, int h, int, int, int)
try
{
    at<int>(v, 0x1aae) = w;
    at<int>(v, 0x1ab2) = h;
    at<int>(v, 0x1ab6) = 32;
    at<int>(v, 0x1aba) = at<int>(v, 0x1abe) = 0;
    return 0;
}
OV_FAILURE(E_FAIL)
METHOD Primary(P v, void *, Pixels **out, unsigned flags)
try
{
    detach();
    auto d = std::make_unique<Display>();
    d->video = v;
    d->window = at<HWND>(v, 0);
    d->w = at<unsigned>(v, 0x1aae);
    d->h = at<unsigned>(v, 0x1ab2) = 600;
    require(d->w && d->w <= 4096 && d->h && d->h <= 4096, "canvas");
    startDisplay(*d);
    require(d->w <= 4096, "canvas aspect");
    at<unsigned>(v, 0x1aae) = d->w;
    *game<unsigned *>(0x5f4000) = d->w; // first word of .ovdata (link.cjs)
    d->camera = {0, 0, float(d->w), float(d->h)};
    d->layer.resize(d->w * d->h);
    d->held.reserve(720 * 480);

    report("native DVD player, bicubic %d", d->gpu.cubicMovies);
    d->primary.resize(d->w * d->h);
    d->back.resize(d->w * d->h);
    at<int>(v, 0x1aca) = 1;
    at<int>(v, 0x1ac2) = flags;
    at<int>(v, 0x1a7e) = 32;
    at<int>(v, 0x34) = 0;
    report("primary %u x %u desktop %u x %u MSAA %u", d->w, d->h, d->gpu.width, d->gpu.height, d->gpu.samples);
    display = std::move(d);
    BindCanvas(v);
    if (out)
        *out = &display->primary;
    registerMouse(display->window);
    display->original = (WNDPROC)SetWindowLongPtrA(display->window, GWLP_WNDPROC, LONG_PTR(route));
    SetTimer(display->window, refresh, 10, nullptr);
    return S_OK;
}
catch (HRESULT hr)
{
    report("primary failed %08lx", hr);
    return hr;
}
catch (...)
{
    diagnostics::log("Exception in %s",__FUNCTION__);
    report("primary exception");
    return E_FAIL;
}
METHOD Back(P v, void *, Pixels **out, unsigned)
try
{
    if (!display)
        return E_FAIL;
    if (FAILED(BindCanvas(v)))
        return E_FAIL;
    if (out)
        *out = &display->back;
    return 0;
}
OV_FAILURE(E_FAIL)
METHOD Flip(P, void *, unsigned)
try
{
    if (!display)
        return E_FAIL;
    auto &d = *display;
    d.publish();

    d.inFrame = false;
    d.present(true);
    return S_OK;
}
OV_FAILURE(E_FAIL)
