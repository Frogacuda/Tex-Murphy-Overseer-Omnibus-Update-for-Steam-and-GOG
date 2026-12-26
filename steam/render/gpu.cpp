#include "gpu.h"
#include "../diagnostics.h"
#include <shaders/world.h>
#include <shaders/overlay.h>
#include <shaders/surface.h>
#include <shaders/opaqueSurface.h>
#include <emmintrin.h>
#include <shaders/displayGamma.h>
#include <shaders/layer.h>
#include <shaders/ellipse.h>
#include <shaders/dots.h>
#include <shaders/film.h>
#include <shaders/filmRange.h>
#include <shaders/linearRange.h>
namespace native
{
constexpr DXGI_FORMAT color = DXGI_FORMAT_R8G8B8A8_UNORM, depth = DXGI_FORMAT_D24_UNORM_S8_UINT;
static D3D11_TEXTURE2D_DESC desc(unsigned w, unsigned h, DXGI_FORMAT format, unsigned bind, unsigned samples = 1)
{
    D3D11_TEXTURE2D_DESC t = {};
    t.Width = w;
    t.Height = h;
    t.MipLevels = t.ArraySize = 1;
    t.Format = format;
    t.SampleDesc.Count = samples;
    t.BindFlags = bind;
    return t;
}
void Gpu::disconnect()
{
    if (!ctx)
        return;
    ctx->ClearState();
    finalView.Reset();
    finalImage.Reset();
    if (swap)
    {
        BOOL exclusive = FALSE;
        if (SUCCEEDED(swap->GetFullscreenState(&exclusive, nullptr)) && exclusive)
            swap->SetFullscreenState(FALSE, nullptr);
        swap.Reset();
    }
    ctx->Flush();
}
void Gpu::connect(HWND window, bool exclusive)
{
    auto w = width, h = height;
    if (window)
    {
        ComPtr<IDXGIDevice> dx;
        ComPtr<IDXGIAdapter> adapter;
        ComPtr<IDXGIFactory> factory;
        check(dev.As(&dx));
        check(dx->GetAdapter(&adapter));
        check(adapter->GetParent(IID_PPV_ARGS(&factory)));
        DXGI_ADAPTER_DESC desc{};
        if (SUCCEEDED(adapter->GetDesc(&desc)))
            diagnostics::log("GPU %04x:%04x, %ux%u, exclusive %d, software %d",
                             desc.VendorId,desc.DeviceId,w,h,exclusive,software);
        DXGI_SWAP_CHAIN_DESC s = {};
        s.BufferDesc.Width = w;
        s.BufferDesc.Height = h;
        s.BufferDesc.Format = color;
        s.SampleDesc.Count = 1;
        s.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        s.BufferCount = 2;
        s.OutputWindow = window;
        s.Windowed = TRUE;
        s.SwapEffect = exclusive ? DXGI_SWAP_EFFECT_DISCARD : DXGI_SWAP_EFFECT_FLIP_DISCARD;
        if (exclusive)
            s.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        if (FAILED(factory->CreateSwapChain(dev.Get(), &s, &swap)))
        {
            s.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
            check(factory->CreateSwapChain(dev.Get(), &s, &swap));
        }
        factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER);
        if (exclusive)
        {
            ComPtr<IDXGIOutput> output;
            check(swap->GetContainingOutput(&output));
            UINT count = 0;
            if (SUCCEEDED(output->GetDisplayModeList(color,0,&count,nullptr)) && count && count < 16384)
            {
                std::vector<DXGI_MODE_DESC> modes(count);
                if (SUCCEEDED(output->GetDisplayModeList(color,0,&count,modes.data())))
                    for (auto &mode : modes)
                    {
                        auto &best = s.BufferDesc.RefreshRate;
                        auto rate = mode.RefreshRate;
                        if (mode.Width == w && mode.Height == h && rate.Denominator && rate.Numerator &&
                            (!best.Denominator || uint64_t(rate.Numerator)*best.Denominator >
                             uint64_t(best.Numerator)*rate.Denominator))
                            best = rate;
                    }
            }
            check(swap->SetFullscreenState(TRUE, output.Get()));
            check(swap->ResizeTarget(&s.BufferDesc));
            check(swap->ResizeBuffers(2, w, h, color, s.Flags));
        }
        check(swap->GetBuffer(0, IID_PPV_ARGS(&finalImage)));
    }
    else
    {
        auto target = desc(w, h, color, D3D11_BIND_RENDER_TARGET);
        check(dev->CreateTexture2D(&target, nullptr, &finalImage));
    }
    check(dev->CreateRenderTargetView(finalImage.Get(), nullptr, &finalView));
}
void Gpu::init(HWND window, unsigned w, unsigned h, bool warp)
{
    width = w;
    height = h;
    D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
    auto create = [&](D3D_DRIVER_TYPE type) {
        return D3D11CreateDevice(nullptr, type, nullptr, 0, levels, 3, D3D11_SDK_VERSION, &dev, &level, &ctx);
    };
    if (warp || FAILED(create(D3D_DRIVER_TYPE_HARDWARE)))
    {
        check(create(D3D_DRIVER_TYPE_WARP));
        software = true;
        anisotropic = allowMSAA = false;
        cubicMovies = false;
    }
    samples = 1;
    if (allowMSAA && !software)
        for (UINT n : {4u, 2u})
        {
            UINT cq = 0, dq = 0;
            if (SUCCEEDED(dev->CheckMultisampleQualityLevels(color, n, &cq)) &&
                SUCCEEDED(dev->CheckMultisampleQualityLevels(depth, n, &dq)) && cq && dq)
            {
                samples = n;
                break;
            }
        }
    // Limit only WARP's world raster. Keep presentation, movie, text,
    // cursor coordinates and menu geometry at the requested resolution.
    sceneW = w;
    sceneH = h;
    constexpr double worldBudget = 1920.0 * 1080;
    if (software && double(w) * h > worldBudget)
    {
        const double scale = std::sqrt(worldBudget / (double(w) * h));
        sceneW = std::max(1u, unsigned(std::lround(w * scale)));
        sceneH = std::max(1u, unsigned(std::lround(h * scale)));
    }
    const bool scaleWorld = sceneW != w || sceneH != h;
    auto target = desc(sceneW, sceneH, color, D3D11_BIND_RENDER_TARGET |
                       (scaleWorld ? D3D11_BIND_SHADER_RESOURCE : 0), samples);
    check(dev->CreateTexture2D(&target, nullptr, &scene));
    check(dev->CreateRenderTargetView(scene.Get(), nullptr, &sceneView));
    if (scaleWorld)
        check(dev->CreateShaderResourceView(scene.Get(), nullptr, &scaledScene));
    target = desc(sceneW, sceneH, depth, D3D11_BIND_DEPTH_STENCIL, samples);
    ComPtr<ID3D11Texture2D> db;
    check(dev->CreateTexture2D(&target, nullptr, &db));
    check(dev->CreateDepthStencilView(db.Get(), nullptr, &z));
    connect(window, false);
    check(dev->CreateVertexShader(world, sizeof(world), nullptr, &vs));
    check(dev->CreateVertexShader(overlay, sizeof(overlay), nullptr, &vsUI));
    check(dev->CreatePixelShader(displayGamma, sizeof(displayGamma), nullptr, &psGamma));
    check(dev->CreatePixelShader(surface, sizeof(surface), nullptr, &ps));
    check(dev->CreatePixelShader(dots, sizeof(dots), nullptr, &psDots));
    check(dev->CreatePixelShader(ellipse, sizeof(ellipse), nullptr, &psEllipse));
    check(dev->CreatePixelShader(layer, sizeof(layer), nullptr, &psUI));
    check(dev->CreatePixelShader(film, sizeof(film), nullptr, &psFilm));
    check(dev->CreatePixelShader(filmRange, sizeof(filmRange), nullptr, &psFilmRange));
    check(dev->CreatePixelShader(linearRange, sizeof(linearRange), nullptr, &psLinearRange));
    D3D11_INPUT_ELEMENT_DESC fields[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, color, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0}};
    check(dev->CreateInputLayout(fields, 3, world, sizeof(world), &layout));
    D3D11_SAMPLER_DESC sm = {};
    sm.MaxLOD = D3D11_FLOAT32_MAX;
    sm.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sm.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    auto createSamplers = [&](Samplers &states, D3D11_FILTER filter) {
        sm.Filter = filter;
        sm.MaxAnisotropy = filter == D3D11_FILTER_ANISOTROPIC ? 8 : 1;
        for (unsigned mask = 0; mask < states.size(); ++mask) {
            sm.AddressU = (mask & repeatU) ? D3D11_TEXTURE_ADDRESS_WRAP : D3D11_TEXTURE_ADDRESS_CLAMP;
            sm.AddressV = (mask & repeatV) ? D3D11_TEXTURE_ADDRESS_WRAP : D3D11_TEXTURE_ADDRESS_CLAMP;
            check(dev->CreateSamplerState(&sm, &states[mask]));
        }
    };
    createSamplers(linear, D3D11_FILTER_MIN_MAG_MIP_LINEAR);
    createSamplers(point, D3D11_FILTER_MIN_MAG_MIP_POINT);
    if (!software) createSamplers(aniso, D3D11_FILTER_ANISOTROPIC);
    D3D11_RASTERIZER_DESC rs = {};
    rs.FillMode = D3D11_FILL_SOLID;
    rs.CullMode = D3D11_CULL_NONE;
    rs.DepthClipEnable = TRUE;
    rs.MultisampleEnable = samples > 1;
    check(dev->CreateRasterizerState(&rs, &raster));
    if (software)
    {
        rs.ScissorEnable = TRUE;
        check(dev->CreateRasterizerState(&rs, &clipped));
        check(dev->CreatePixelShader(opaqueSurface, sizeof(opaqueSurface), nullptr, &psOpaque));
    }
    D3D11_BLEND_DESC blend = {};
    blend.AlphaToCoverageEnable = samples > 1;
    auto &rt = blend.RenderTarget[0];
    rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    rt.SrcBlend = rt.SrcBlendAlpha = D3D11_BLEND_ONE;
    rt.DestBlend = rt.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    rt.BlendOp = rt.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    check(dev->CreateBlendState(&blend, &cutout));
    blend.AlphaToCoverageEnable = FALSE;
    rt.BlendEnable = TRUE;
    check(dev->CreateBlendState(&blend, &over));
    // White XOR on the old canvas inverted the destination under each dot.
    rt.SrcBlend = D3D11_BLEND_INV_DEST_COLOR;
    rt.DestBlend = D3D11_BLEND_ZERO;
    rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
    check(dev->CreateBlendState(&blend, &invert));
    D3D11_BUFFER_DESC cb = {};
    cb.ByteWidth = 32;
    cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    check(dev->CreateBuffer(&cb, nullptr, &view));
}
void Gpu::upload(unsigned slot, const Image &im)
{
    if (slot >= textures.size() || im.indices.size() != uint64_t(im.w) * im.h)
        throw std::runtime_error("upload");
    im.expandInto(texturePixels);
    uploadPixels(slot, im.w, im.h, texturePixels.data(), im.keyed);
}
void Gpu::uploadPixels(unsigned slot, unsigned w, unsigned h, const Pixel *pixels, bool hasKey)
{
    require(slot < textures.size() && pixels, "texture upload");
    keyed[slot] = hasKey;
    auto t = desc(w, h, color, D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET);
    t.MipLevels = 0;
    t.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    ComPtr<ID3D11Texture2D> tex;
    check(dev->CreateTexture2D(&t, nullptr, &tex));
    ctx->UpdateSubresource(tex.Get(), 0, nullptr, pixels, w * 4, 0);
    check(dev->CreateShaderResourceView(tex.Get(), nullptr, textures[slot].ReleaseAndGetAddressOf()));
    ctx->GenerateMips(textures[slot].Get());
}
void Gpu::refresh(unsigned slot, const Image &im)
{
    if (slot >= textures.size() || !textures[slot] || im.indices.size() != uint64_t(im.w) * im.h)
        throw std::runtime_error("refresh");
    ComPtr<ID3D11Resource> texture;
    textures[slot]->GetResource(&texture);
    im.expandInto(texturePixels);
    ctx->UpdateSubresource(texture.Get(), 0, nullptr, texturePixels.data(), im.w * 4, 0);
    ctx->GenerateMips(textures[slot].Get());
}
void Gpu::triangles(const Vertex *src, unsigned n, unsigned slot, unsigned repeatMask)
{
    if (n < 3 || n > 4096 || slot >= textures.size() || !textures[slot])
        return;
    submission.append(src,n,slot,repeatMask);
}
void Gpu::draw(Rect rect)
{
    auto area = clientW ? output(unsigned(rect.w), unsigned(rect.h)) : Rect{0, 0, float(width), float(height)};
    const float sx = float(sceneW) / width, sy = float(sceneH) / height;
    D3D11_VIEWPORT vp{area.x * sx, area.y * sy, area.w * sx, area.h * sy, 0, 1};
    ctx->RSSetViewports(1, &vp);
    ctx->RSSetState(raster.Get());
    float black[] = {0, 0, 0, 1};
    ctx->ClearRenderTargetView(sceneView.Get(), black);
    ctx->ClearDepthStencilView(z.Get(), D3D11_CLEAR_DEPTH, 1, 0);
    if (!submission.vertices)
        return;
    if (submission.vertices > capacity)
    {
        const unsigned requested = std::max(8192u, std::min(unsigned(UINT_MAX/sizeof(Vertex)),
                                                            submission.vertices + submission.vertices/2));
        D3D11_BUFFER_DESC vb = {};
        vb.ByteWidth = sizeof(Vertex) * requested;
        vb.Usage = D3D11_USAGE_DYNAMIC;
        vb.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        vb.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        ComPtr<ID3D11Buffer> next;
        check(dev->CreateBuffer(&vb, nullptr, &next));
        verts = std::move(next);
        capacity = requested;
    }
    D3D11_MAPPED_SUBRESOURCE map;
    check(ctx->Map(verts.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &map));
    submission.write(static_cast<Vertex *>(map.pData));
    ctx->Unmap(verts.Get(), 0);
    float data[] = {rect.x, rect.y, rect.w, rect.h, 1.f, 0, 0, 0};
    ctx->UpdateSubresource(view.Get(), 0, nullptr, data, 0, 0);
    ctx->PSSetConstantBuffers(0, 1, view.GetAddressOf());
    ctx->VSSetConstantBuffers(0, 1, view.GetAddressOf());
    ctx->OMSetRenderTargets(1, sceneView.GetAddressOf(), z.Get());
    ctx->OMSetBlendState(cutout.Get(), nullptr, ~0u);
    unsigned stride = 32, offset = 0;
    ctx->IASetVertexBuffers(0, 1, verts.GetAddressOf(), &stride, &offset);
    ctx->IASetInputLayout(layout.Get());
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->VSSetShader(vs.Get(), nullptr, 0);
    ID3D11PixelShader *active = nullptr;
    const bool useAniso = !software && anisotropic;
    const auto &samplers = !trilinear ? point : useAniso ? aniso : linear;
    for (auto b : submission.batches)
    {
        auto shader = software && !keyed[b.slot] ? psOpaque.Get() : ps.Get();
        if (active != shader)
        {
            ctx->PSSetShader(shader, nullptr, 0);
            active = shader;
        }
        ctx->PSSetSamplers(0, 1, samplers[b.repeatMask].GetAddressOf());
        ctx->PSSetShaderResources(0, 1, textures[b.slot].GetAddressOf());
        ctx->Draw(b.count, b.first);
    }
    ctx->OMSetRenderTargets(0, nullptr, nullptr);
}
// A WARP frame often contains only a pointer over the world or captions
// over a movie. Find the occupied part of the premultiplied overlay using
// SSE2. Recompose the background every frame, including under the old cursor.
static D3D11_BOX visibleOverlay(const Pixel *pixels, unsigned w, unsigned h)
{
    D3D11_BOX box{w, h, 0, 0, 0, 1};
    const auto zero = _mm_setzero_si128();
    for (unsigned y = 0; y < h; ++y)
    {
        auto line = pixels + y * w;
        unsigned first = 0, last = w;
        auto clear = [&](unsigned x) {
            auto block = _mm_loadu_si128(reinterpret_cast<const __m128i *>(line + x));
            return _mm_movemask_epi8(_mm_cmpeq_epi8(block, zero)) == 0xffff;
        };
        while (first + 4 <= w && clear(first))
            first += 4;
        while (first < w && !line[first])
            ++first;
        if (first == w)
            continue;
        while (last >= first + 4 && clear(last - 4))
            last -= 4;
        box.left = std::min(box.left, first);
        box.right = std::max(box.right, last);
        box.top = std::min(box.top, y);
        box.bottom = y + 1;
    }
    return box;
}
void Gpu::compose(const Pixel *pixels, unsigned w, unsigned h, bool showWorld, const MovieFit *movie,
                  const Pixel *picture, bool immediate, const Pixel *artwork, Page page, bool heldPuzzle,
                  const Pixel *subtitles, VoicePlane voice, const CanvasDamage *damage, const UiEllipses *plates, const UiOverlays &overlays)
{
    // The final gamma pass covers the matte and the artwork together.
    // Dominant borders in EXAM GIF/FLC files and OVERSEER.GIF respectively.
    const bool interfacePage = page == Page::Interface;
    const float shade = page == Page::Inspection ? 16.f : 0.f;
    bool titleMatte = artwork && !heldPuzzle && interfacePage;
    float clear[] = {(titleMatte ? 11.f : shade) / 255.f, (titleMatte ? 5.f : shade) / 255.f,
                     (titleMatte ? 7.f : shade) / 255.f, 1};
    const bool adjust = gammaPower != 1.f;
    if (adjust && !compositeImage)
    {
        auto t = desc(width, height, color, D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE);
        ComPtr<ID3D11Texture2D> image;
        check(dev->CreateTexture2D(&t, nullptr, &image));
        check(dev->CreateRenderTargetView(image.Get(), nullptr, compositeTarget.ReleaseAndGetAddressOf()));
        check(dev->CreateShaderResourceView(image.Get(), nullptr, compositeSource.ReleaseAndGetAddressOf()));
        compositeImage = std::move(image);
    }
    auto target = adjust ? compositeTarget.Get() : finalView.Get();
    auto destination = adjust ? compositeImage.Get() : finalImage.Get();
    if (!showWorld)
        ctx->ClearRenderTargetView(target, clear);
    else if (scaledScene)
    {
        D3D11_VIEWPORT vp{0, 0, float(width), float(height), 0, 1};
        ctx->RSSetViewports(1, &vp);
        ctx->RSSetState(raster.Get());
        ctx->IASetInputLayout(nullptr);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->OMSetRenderTargets(1, &target, nullptr);
        ctx->OMSetBlendState(nullptr, nullptr, ~0u);
        ctx->VSSetShader(vsUI.Get(), nullptr, 0);
        ctx->PSSetShader(psOpaque.Get(), nullptr, 0);
        ctx->PSSetSamplers(0, 1, linear[0].GetAddressOf());
        ctx->PSSetShaderResources(0, 1, scaledScene.GetAddressOf());
        ctx->Draw(3, 0);
        ID3D11ShaderResourceView *empty = nullptr;
        ctx->PSSetShaderResources(0, 1, &empty);
        ctx->OMSetRenderTargets(0, nullptr, nullptr);
    }
    else if (samples > 1)
        ctx->ResolveSubresource(destination, 0, scene.Get(), 0, color);
    else
        ctx->CopyResource(destination, scene.Get());
    if (pixels)
    {
        if (w != uiW || h != uiH)
        {
            auto t = desc(w, h, color, D3D11_BIND_SHADER_RESOURCE);
            check(dev->CreateTexture2D(&t, nullptr, ui.ReleaseAndGetAddressOf()));
            check(dev->CreateShaderResourceView(ui.Get(), nullptr, uiView.ReleaseAndGetAddressOf()));
            uiRevision = 0;
            uiW = w;
            uiH = h;
        }
        const bool sparse = software && interfacePage && (showWorld || picture);
        D3D11_BOX full{0, 0, 0, w, h, 1};
        auto box = sparse ? (damage ? damage->visible : visibleOverlay(pixels, w, h)) : full;
        bool hasUI = box.right != 0;
        // A transient drag, device recreation or missed revision requires a
        // complete refresh. Erased rows count too, even when the UI is empty.
        if (!damage || !uiRevision || (uiRevision != damage->revision && uiRevision + 1 != damage->revision))
            ctx->UpdateSubresource(ui.Get(), 0, nullptr, pixels, 4 * w, 0);
        else if (uiRevision != damage->revision)
        {
            auto &area = damage->dirty;
            if (area.right)
                ctx->UpdateSubresource(ui.Get(), 0, &area, pixels + area.top * w + area.left, 4 * w, 0);
            else
                ctx->UpdateSubresource(ui.Get(), 0, nullptr, pixels, 4 * w, 0);
        }
        uiRevision = damage ? damage->revision : 0;
        ctx->PSSetConstantBuffers(0, 1, view.GetAddressOf());
        auto beginOverlay = [&] {
            ctx->IASetInputLayout(nullptr);
            ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            ctx->OMSetRenderTargets(1, &target, nullptr);
            ctx->OMSetBlendState(over.Get(), nullptr, ~0u);
            ctx->VSSetShader(vsUI.Get(), nullptr, 0);
        };
        auto renderLayer = [&](Rect src, Rect r, bool video = false, bool backdrop = false, bool text = false, ID3D11ShaderResourceView *sprite = nullptr) {
            // D3D can drop the last column of a fractional viewport. Cover
            // whole pixel centers but sample in the original continuous view.
            if (r.w<=0 || r.h<=0) return;
            float data[] = {src.x,src.y,src.w,src.h,r.x,r.y,1.f/r.w,1.f/r.h};
            D3D11_VIEWPORT vp{r.x,r.y,r.w,r.h,0,1};
            if (!video) {
                vp.TopLeftX=std::ceil(r.x-.5f);
                vp.TopLeftY=std::ceil(r.y-.5f);
                vp.Width=std::ceil(r.x+r.w-.5f)-vp.TopLeftX;
                vp.Height=std::ceil(r.y+r.h-.5f)-vp.TopLeftY;
                if (vp.Width<=0 || vp.Height<=0) return;
            }
            ctx->UpdateSubresource(view.Get(), 0, nullptr, data, 0, 0);
            ctx->RSSetViewports(1, &vp);
            if (sparse && !sprite && !video && !backdrop && !text)
            {
                float sx = r.w / w, sy = r.h / h;
                D3D11_RECT clip{LONG(std::floor(r.x + (box.left - .5f) * sx)),
                                LONG(std::floor(r.y + (box.top - .5f) * sy)),
                                LONG(std::ceil(r.x + (box.right + .5f) * sx)),
                                LONG(std::ceil(r.y + (box.bottom + .5f) * sy))};
                ctx->RSSetState(clipped.Get());
                ctx->RSSetScissorRects(1, &clip);
            }
            else
                ctx->RSSetState(raster.Get());
            beginOverlay();
            auto shader = psUI.Get();
            if (video)
            {
                if (cubicMovies)
                    shader = expandMovieRange ? psFilmRange.Get() : psFilm.Get();
                else if (expandMovieRange)
                    shader = psLinearRange.Get();
            }
            ctx->PSSetShader(shader, nullptr, 0);
            ctx->PSSetSamplers(0, 1, linear[0].GetAddressOf());
            ctx->PSSetShaderResources(0, 1,
                                      sprite     ? &sprite
                                      : text       ? subtitleView.GetAddressOf()
                                      : video    ? dvdView.GetAddressOf()
                                      : backdrop ? titleView.GetAddressOf()
                                                 : uiView.GetAddressOf());
            ctx->Draw(3, 0);
        };
        const auto uiLayout = project(content(page,w,h));
        const auto &canvas = uiLayout.area;
        constexpr auto art=ViewSpace::original();
        const auto artworkLayout=project(art);
        constexpr int stripW=CaptionStrip::width, stripH=CaptionStrip::height;
        auto strip=artworkLayout.project({0,float(art.h-stripH),stripW,stripH});
        const bool showingMovie=picture && movie && movie->active;
        if (showingMovie)
        {
            const auto frame=movie->full ? output(4,3) : output(16,9);
            strip=CaptionStrip::movie(frame,float(height),movie->full);
            if (!dvdView)
            {
                auto t = desc(720, 480, color, D3D11_BIND_SHADER_RESOURCE);
                check(dev->CreateTexture2D(&t, nullptr, dvdImage.ReleaseAndGetAddressOf()));
                check(dev->CreateShaderResourceView(dvdImage.Get(), nullptr, dvdView.ReleaseAndGetAddressOf()));
            }
            ctx->UpdateSubresource(dvdImage.Get(), 0, nullptr, picture, 720 * 4, 0);
            renderLayer(
                {0, movie->full ? 0.f : float(MovieFit::top), 720.f, movie->full ? 480.f : float(MovieFit::lines)},
                frame, true);
        }
        auto renderText = [&](const Pixel *data, unsigned tw, unsigned th, Rect r) {
            if (!subtitleView || tw!=textW || th!=textH)
            {
                auto t = desc(tw, th, color, D3D11_BIND_SHADER_RESOURCE);
                check(dev->CreateTexture2D(&t, nullptr, subtitleImage.ReleaseAndGetAddressOf()));
                check(dev->CreateShaderResourceView(subtitleImage.Get(), nullptr, subtitleView.ReleaseAndGetAddressOf()));
                textW=tw;
                textH=th;
            }
            ctx->UpdateSubresource(subtitleImage.Get(), 0, nullptr, data, tw * 4, 0);
            renderLayer({0, 0, float(tw), float(th)}, r, false, false, true);
        };
        if (showingMovie && subtitles)
            renderText(subtitles,stripW,stripH,strip);
        if (artwork && interfacePage)
        {
            if (!titleView)
            {
                auto t = desc(art.w, art.h, color, D3D11_BIND_SHADER_RESOURCE);
                D3D11_SUBRESOURCE_DATA initial{artwork, art.w * sizeof(Pixel), 0};
                check(dev->CreateTexture2D(&t, &initial, titleImage.ReleaseAndGetAddressOf()));
                check(dev->CreateShaderResourceView(titleImage.Get(), nullptr, titleView.ReleaseAndGetAddressOf()));
            }
            renderLayer(artworkLayout.view.source(), artworkLayout.area, false, true);
        }
        // Keep plates below opaque icons and labels, independent of the
        // software renderer's sparse texture bounds and the UI damage cache.
        if (showWorld && plates && plates->count)
        {
            beginOverlay();
            ctx->RSSetState(raster.Get());
            ctx->PSSetShader(psEllipse.Get(), nullptr, 0);
            for (unsigned i = 0; i < plates->count; ++i)
            {
                Rect b = uiLayout.project(plates->bounds[i]);
                float x = b.x, y = b.y;
                float rx = b.w / 2, ry = b.h / 2;
                if (rx <= 0 || ry <= 0) continue;
                float left = std::max(canvas.x, std::floor(x - 1));
                float top = std::max(canvas.y, std::floor(y - 1));
                float right = std::min(canvas.x + canvas.w, std::ceil(x + 2 * rx + 1));
                float bottom = std::min(canvas.y + canvas.h, std::ceil(y + 2 * ry + 1));
                if (right <= left || bottom <= top) continue;
                D3D11_VIEWPORT vp{left, top, right - left, bottom - top, 0, 1};
                ctx->RSSetViewports(1, &vp);
                float data[] = {x + rx, y + ry, rx, ry, plates->red, plates->green, plates->blue, plates->alpha};
                ctx->UpdateSubresource(view.Get(), 0, nullptr, data, 0, 0);
                ctx->Draw(3, 0);
            }
        }
        if (!interfacePage || hasUI)
            renderLayer(uiLayout.view.source(), canvas);
        // Dynamic artwork has independent textures. Its motion never dirties
        // the backing UI, even on WARP when the canvas has no visible rows.
        auto drawSprite = [&](const UiSprite &s, UiTexture &t) {
            if (!s.pixels) return;
            Rect src = s.source, dest{};
            if (!uiLayout.place(s.x,s.y,src,dest)) return;
            if (!t.view || t.width != s.width || t.height != s.height) {
                auto format = desc(s.width, s.height, color, D3D11_BIND_SHADER_RESOURCE);
                UiTexture fresh;
                check(dev->CreateTexture2D(&format, nullptr, &fresh.image));
                check(dev->CreateShaderResourceView(fresh.image.Get(), nullptr, &fresh.view));
                fresh.width = s.width;
                fresh.height = s.height;
                t = std::move(fresh);
            }
            if (!s.revision || s.revision != t.revision) {
                ctx->UpdateSubresource(t.image.Get(), 0, nullptr, s.pixels, 4 * s.width, 0);
                t.revision = s.revision;
            }
            renderLayer(src, dest, false, false, false, t.view.Get());
        };
        drawSprite(overlays.panel, panelTexture);
        drawSprite(overlays.tip, tipTexture);
        drawSprite(overlays.tipLabel, tipLabelTexture);
        drawSprite(overlays.item, itemTexture);
        drawSprite(overlays.cursor, cursorTexture);
        const auto &outline = overlays.outline;
        if (outline.w > 1 && outline.h > 1) {
            beginOverlay();
            ctx->RSSetState(raster.Get());
            ctx->OMSetBlendState(invert.Get(), nullptr, ~0u);
            ctx->PSSetShader(psDots.Get(), nullptr, 0);
            auto edge = [&](float x, float y, float dx, float dy) {
                const auto r = uiLayout.project({x,y,dx,dy});
                D3D11_VIEWPORT vp{r.x,r.y,r.w,r.h,0,1};
                float data[] = {0, 0, dx, dy, dx > 1 ? 1.f : 0.f, 0, 0, 0};
                ctx->RSSetViewports(1, &vp);
                ctx->UpdateSubresource(view.Get(), 0, nullptr, data, 0, 0);
                ctx->Draw(3, 0);
            };
            edge(outline.x, outline.y, outline.w, 1);
            edge(outline.x, outline.y + outline.h - 1, outline.w, 1);
            edge(outline.x, outline.y, 1, outline.h);
            edge(outline.x + outline.w - 1, outline.y, 1, outline.h);
        }
        if (voice.pixels)
        {
            auto r = voice.docked ? strip : voice.project(project(voice.space).area);
            renderText(voice.pixels,voice.w,voice.h,r);
        }
        ctx->OMSetRenderTargets(0, nullptr, nullptr);
    }
    if (adjust)
    {
        const float data[] = {0, 0, float(width), float(height), gammaPower, 0, 0, 0};
        ctx->UpdateSubresource(view.Get(), 0, nullptr, data, 0, 0);
        ctx->PSSetConstantBuffers(0, 1, view.GetAddressOf());
        D3D11_VIEWPORT vp{0, 0, float(width), float(height), 0, 1};
        ctx->RSSetViewports(1, &vp);
        ctx->RSSetState(raster.Get());
        ctx->IASetInputLayout(nullptr);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->OMSetRenderTargets(1, finalView.GetAddressOf(), nullptr);
        ctx->OMSetBlendState(nullptr, nullptr, ~0u);
        ctx->VSSetShader(vsUI.Get(), nullptr, 0);
        ctx->PSSetShader(psGamma.Get(), nullptr, 0);
        ctx->PSSetShaderResources(0, 1, compositeSource.GetAddressOf());
        ctx->Draw(3, 0);
        ID3D11ShaderResourceView *empty = nullptr;
        ctx->PSSetShaderResources(0, 1, &empty);
        ctx->OMSetRenderTargets(0, nullptr, nullptr);
    }
    if (swap)
        check(swap->Present(immediate ? 0 : 1, 0));
}
std::vector<Pixel> Gpu::readback()
{
    auto t = desc(width, height, color, 0);
    t.Usage = D3D11_USAGE_STAGING;
    t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> copy;
    check(dev->CreateTexture2D(&t, nullptr, &copy));
    ctx->CopyResource(copy.Get(), finalImage.Get());
    std::vector<Pixel> result(width * height);
    D3D11_MAPPED_SUBRESOURCE m;
    check(ctx->Map(copy.Get(), 0, D3D11_MAP_READ, 0, &m));
    for (unsigned i = 0; i < height; i++)
        memcpy(result.data() + width * i, (uint8_t *)m.pData + i * m.RowPitch, width * 4);
    ctx->Unmap(copy.Get(), 0);
    return result;
}
} // namespace native
