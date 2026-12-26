METHOD ClearMaps(P)
try
{
    if (display)
    {
        auto &d = *display;
        d.gpu.submission.clear();
        d.gpu.textures = {};
        // Release each image separately to avoid a 256 KiB stack temporary.
        for (auto &image : d.images)
            image = Image{};
        controls::motion.reset();
        d.map = Map{};
        d.hasScene = false;
        d.wheelDegrees = 0;
        d.inFrame = false;
    }
    return 0;
}
OV_FAILURE(0)
METHOD Register(P, void *, P source, unsigned slot, unsigned *handle)
try
{
    if (!display || !source || slot >= display->images.size())
        return E_INVALIDARG;
    auto &d = *display;
    if (!slot || d.map.data.empty())
    {
        d.map.load(readMap(at<HFILE>(source, 0)));
        at<unsigned>(source, 0x34) = 0;
        report("map slots %u records %u anim %u", d.map.slots, d.map.records, at<unsigned>(source, 0x68));
    }
    require(slot < d.map.slots, "bad slot");
    auto &image = d.images[slot];
    image = d.map.texture(slot);
    d.gpu.upload(slot, image);
    auto entries = at<P>(source, 0xa4);
    at<unsigned>(entries, 20 * slot + 4) = 0;
    if (handle)
        *handle = slot;
    if (slot + 1 == d.map.slots)
        report("uploaded %u materials", slot + 1);
    return 0;
}
catch (std::exception &e)
{
    report("slot %u %s", slot, e.what());
    return E_FAIL;
}
catch (HRESULT hr)
{
    report("slot %u %08lx", slot, hr);
    return hr;
}
OV_FAILURE(E_FAIL)
METHOD Begin(P)
try
{
    if (!display)
        return E_FAIL;
    auto &d = *display;
    d.resetBackdrop();
    d.inFrame = true;
    std::fill(d.back.begin(), d.back.end(), transparent);
    return S_OK;
}
OV_FAILURE(0)
METHOD Draw(P, void *, const Vertex *v, const int *starts, const int *counts, const short *const *faces, int polys)
try
{
    if (!display || (polys && (!v || !starts || !counts || !faces))) return E_INVALIDARG;
    auto &d = *display;
    auto &g = d.gpu;
    g.submission.clear();
    if (polys < 0 || polys > 50000)
        return E_INVALIDARG;
    for (int i = 0; i < polys; i++)
    {
        if (!faces[i] || starts[i] < 0 || counts[i] < 3)
            continue;
        unsigned slot = unsigned(faces[i][3]);
        if (faces[i][5] == regions::SceneFace::panorama) {
            if (!g.textures[Gpu::panorama]) corridor::upload(g, d.images);
            slot = Gpu::panorama;
        }
        g.triangles(v + starts[i], counts[i], slot, v[starts[i]].repeatMask);
    }
    if (d.flips < 3)
        report("polygons %d triangles %u draws %u", polys, g.submission.vertices / 3, unsigned(g.submission.batches.size()));
    g.draw(d.camera);
    d.hasScene = true;
    return 0;
}
catch (HRESULT hr)
{
    if (display) display->graphicsError(hr);
    report("world draw %08lx", hr);
    return hr;
}
catch (...)
{
    diagnostics::log("Exception in %s",__FUNCTION__);
    return E_FAIL;
}
METHOD Present(P)
try
{
    if (!display)
        return E_FAIL;
    auto &d = *display;
    d.publish();
    if (!d.movie.active)
        d.held.clear();
    return S_OK;
}
OV_FAILURE(E_FAIL)
extern "C" void WINAPI AfterWorld()
try
{
    auto cursor = []() {
        auto manager = gameAbi::slot(gameSlot::windows);
        return manager ? gameView::windows(manager).cursor : nullptr;
    };
    if (auto c = cursor()) game<void(__fastcall *)(P)>(gameEntry::showGamePointer)(c);
    if (display)
    {
        display->inFrame = false;
        display->present(true);
    }
    if (auto c = cursor()) game<void(__fastcall *)(P)>(0x4d51a7)(c);
}
OV_FAILURE_VOID
// In the indexed profile the game's animator writes byte indices between
// lock and unlock, and may change palette entries during the same update.
METHOD Indices(P, void *, unsigned slot, int *pitch)
try
{
    if (!display || slot >= 256 || !pitch)
        return 0;
    auto &im = display->images[slot];
    *pitch = im.w;
    return reinterpret_cast<int>(im.indices.data());
}
OV_FAILURE(0)
METHOD Refresh(P, void *, unsigned slot)
try
{
    if (!display || slot >= 256)
        return E_INVALIDARG;
    auto &d = *display;
    auto &im = d.images[slot];
    if (!im.w)
        return E_INVALIDARG;
    d.gpu.refresh(slot, im);
    return 0;
}
catch (...)
{
    diagnostics::log("Exception in %s",__FUNCTION__);
    return E_FAIL;
}
METHOD Palette(P, void *, unsigned slot, const Pixel *entries, unsigned n)
try
{
    if (!display || slot >= 256 || !entries || n > 256)
        return E_INVALIDARG;
    std::copy_n(entries, n, display->images[slot].palette.begin());
    return Refresh(nullptr, nullptr, slot);
}
OV_FAILURE(E_FAIL)
METHOD Slot(P, void *, unsigned id)
try
{
    return id < 256 ? int(id) : -1;
}
OV_FAILURE(0)
METHOD Replace(P, void *, unsigned id, P data)
try
{
    if (!display || id >= 256 || !data)
        return E_INVALIDARG;
    auto &im = display->images[id];
    if (at<unsigned>(data, 0) != im.w || at<unsigned>(data, 4) != im.h)
        return E_INVALIDARG;
    auto indices = at<void *>(data, 32);
    if (!indices || !at<Pixel *>(data, 28) || im.indices.empty())
        return E_INVALIDARG;
    memmove(im.indices.data(), indices, im.indices.size());
    return Palette(nullptr, nullptr, id, at<Pixel *>(data, 28), 256);
}
OV_FAILURE(E_FAIL)
