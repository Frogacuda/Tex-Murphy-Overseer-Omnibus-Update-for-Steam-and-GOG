extern "C" P __fastcall InitCanvasState(P state, void *)
{
    // Only the fields owned by the canvas are reset here.
    for (int offset : {4, 8, 12, 0x14, 0x18, 0x1c, 0x20, 0x30, 0x34, 0x38,
                       0x3c, 0x1896, 0x189a, 0x1aaa, 0x1aca})
        at<int>(state, offset) = 0;
    memset(state + 0x1a7e, 0, 0x28);
    at<int>(state, 0x1ace) = 3;
    return state;
}

extern "C" void __fastcall FinishCanvasState(P state, void *)
{
    ReleaseCanvas(state);
}

extern "C" void __fastcall CopySceneSettings(P self, void *, P destination)
{
    memcpy(destination ? destination : self + 0x41, gameAbi::slot(gameSlot::defaults) + 0x218, 20);
}

extern "C" int __fastcall HasWindowAncestor(P window, void *, P target)
{
    for (; window; window = at<P>(window, 0x30))
        if (window == target) return 1;
    return 0;
}

extern "C" void __fastcall UpdateMatchedControl(P self, void *, int)
{
    if (at<int>(self, 0x8c) == at<int>(self, 0x90))
        views::invoke(at<int>(self, 0x94) ? 0x4cfe15 : 0x4cfe46, self);
}

extern "C" int __fastcall VisibleListRow(P self, void *, int row)
{
    int first = at<int>(self, 0x8c);
    if (row < first || row - first >= at<int>(self, 0x90)) return 0;
    return gameUI::isVisible(self);
}

extern "C" unsigned char __fastcall TravelVolumeMask(P, void *, int destination)
{
    if (at<int>(gameAbi::slot(gameSlot::settings), 0x1cc) != 1) return 1;
    unsigned scene = game<P>(0x53b138)[9 * destination + 8];
    return game<P>(0x53dace)[31 * scene];
}

extern "C" HRESULT __fastcall ReleaseViewDisplay(P view, void *)
{
    P displayView = at<P>(view, 0x114);
    if (!displayView) return E_INVALIDARG;
    views::dispatch(displayView, 0x38);
    at<int>(view, 0x110) = 0;
    return S_OK;
}

extern "C" void __fastcall ReplaceRowLabel(P list, void *, int row, const char *label)
{
    if (row < 0 || row >= at<int>(list, 0x84)) return;
    auto offsets = at<int *>(list, 0xb0);
    char *text = at<char *>(list, 0xd8) + offsets[row] + 8;
    // Text occupies a fixed span. Short replacements preserve the suffix.
    memcpy(text, label, (std::min)(strlen(text), strlen(label)));
}

extern "C" HRESULT __fastcall RestoreViewCanvas(P view, void *)
{
    if (!at<P>(view, 0x114)) return S_OK;
    P video = gameAbi::slot(gameSlot::video);
    HRESULT status = BindCanvas(video);
    if (FAILED(status)) return status;
    P screen = gameView::windows().screen;
    game<void(__cdecl *)(P, P)>(0x4ad6fd)(at<P>(video, 12), at<P>(screen, 0x7c));
    game<void(__cdecl *)(P, P)>(0x4ad590)(at<P>(video, 0x1a9e), at<P>(screen, 0x44));
    return views::dispatch<HRESULT>(at<P>(view, 0x114), 0x6c);
}

extern "C" void __cdecl ResetKeyState(int preserve)
{
    BYTE keys[256];
    if (!(preserve & 1) && GetKeyboardState(keys)) {
        for (auto &key : keys) key &= 1;
        SetKeyboardState(keys);
    }
    if (!(preserve & 2))
        for (int key = 0; key < 256; ++key) GetAsyncKeyState(key);
}

extern "C" int __cdecl StartupWindowError(HWND window, const char *detail)
{
    ReleaseGameView();
    char message[512]{};
    int size = LoadStringA(*game<HINSTANCE *>(0x564f0c), 16001, message, sizeof message);
    if (detail) std::snprintf(message + size, sizeof message - size, "\n%s", detail);
    MessageBoxA(window, message, game<const char *>(0x53f020), MB_OK);
    DestroyWindow(window);
    return 0;
}

extern "C" unsigned char __fastcall CaptionFitsPanel(P panel, void *, int index, int row, int width)
{
    int textId = 13000 + at<int *>(panel, 0x221)[index];
    char *text = views::invoke<char *>(gameEntry::lookupGameString, gameAbi::slot(gameSlot::resources), textId);
    using Wrap = char *(__cdecl *)(char *, int, int, char *, int *, P, int);
    while (text && row < 12) {
        char line[256];
        int pixels;
        char *next = game<Wrap>(gameEntry::wrapMovieCaption)(text, width, 0, line, &pixels, at<P>(panel, 0x109), 1);
        if (!next || !*next) return 1;
        if (next == text) break;
        text = next;
        ++row;
    }
    return 0;
}

extern "C" void __fastcall SuspendGameWindows(P manager, void *)
{
    *game<int *>(0x5420d4) = 0;
    auto allow = at<int(__cdecl *)()>(manager, 0x9c);
    if (!allow || allow()) views::dispatch(gameView::windows(manager).root, 0x78);
    P cursor = gameView::windows(manager).cursor;
    views::invoke(gameEntry::readCursorPosition, cursor, manager + 0xb8, manager + 0xbc);
    at<raster::Region>(manager, 0xc0) = at<raster::Region>(cursor, 0x24);
    Confine(nullptr);
}

extern "C" void __fastcall ResumeGameWindows(P manager, void *)
{
    BindCanvas(gameView::windows(manager).video);
    views::dispatch(gameView::windows(manager).root, 0x7c);
    P cursor = gameView::windows(manager).cursor;
    views::invoke(0x4d4fc9, cursor, manager + 0xc0);
    views::invoke(gameEntry::positionGamePointer, cursor, gameView::windows(manager).centerX, gameView::windows(manager).centerY);
    views::dispatch(gameView::windows(manager).root, 0x74, 1);
}

extern "C" void __fastcall ShowMoviePanel(P panel, void *)
{
    P settings = config();
    if (at<int>(settings, 0x1cc) != 1) {
        P movies = gameAbi::slot(gameSlot::movies);
        bool closed = (settings[0x1d4] & 0x81) == 1 && movies &&
                      views::invoke<int>(gameEntry::closeMovie, movies, 0);
        if (closed || (settings[0x1d6] & 8)) game<void(__cdecl *)()>(0x478428)();
    }
    views::invoke(0x4befb9, panel);
}

extern "C" void __fastcall SetStreamPalette(P stream, void *, P colors, int first, int count)
{
    if (!colors || first < 0 || first >= 256 || count <= 0 || count > 256 - first) return;
    P surface = at<P>(stream, 0x9c);
    int depth = at<int>(surface, 0x10);
    unsigned packed[256]{};
    for (int i = 0; i < count; ++i) {
        unsigned b = colors[3*i], g = colors[3*i+1], r = colors[3*i+2];
        if (depth == 15)
            packed[i] = ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
        else if (depth == 16)
            packed[i] = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
        else if (depth == 24 || depth == 32) {
            if (at<int>(surface, 0xc4)) std::swap(r, b);
            packed[i] = (r << 16) | (g << 8) | b;
            if (at<int>(surface, 0xc8)) packed[i] <<= 8;
        }
    }
    memmove(stream + 0xa8 + first * 3, colors, count * 3);
    views::dispatch(at<P>(stream, 0x98), 0x44, packed, first, count);
}

static void syncProjection(P view, P displayView)
{
    P projection = at<P>(view, 0x118);
    views::invoke(0x50e5a7, projection);
    int bounds[4]{};
    views::invoke(0x50e519, projection, bounds, bounds+1, bounds+2, bounds+3);
    views::dispatch(displayView, 0x68, bounds[0], bounds[1], bounds[2], bounds[3]);
    int filter = at<int>(gameAbi::slot(gameSlot::settings), 0x19d);
    views::dispatch(displayView, 0x60, int(filter == 2));
    views::dispatch(displayView, 0x64, int(filter == 1));
}

extern "C" HRESULT __fastcall ResizeSceneView(P view, void *, int x, int y, int height, int width)
{
    if (height <= 0 || width <= 0) return E_INVALIDARG;
    at<int>(view, 0x97c) = x;
    at<int>(view, 0x980) = y;
    at<int>(view, 0x984) = height;
    at<int>(view, 0x988) = width;
    float fov = float(width)/height > 1.4f ? 1.309f : 1.0472f;
    P projection = at<P>(view, 0x118);
    if (at<int>(gameAbi::slot(gameSlot::settings), 0x19d) == 2)
        Camera(projection, nullptr, width/2.f-1, height/2.f-1, x+width/4.f, y+height/4.f, fov);
    else
        Camera(projection, nullptr, float(width), float(height), float(x), float(y), fov);
    if (P displayView = at<P>(view, 0x114)) syncProjection(view, displayView);
    return S_OK;
}

extern "C" HRESULT __fastcall AttachViewDisplay(P view, void *, P displayView, int mode)
{
    at<P>(view, 0x114) = displayView;
    at<int>(view, 0x990) = mode;
    if (*game<int *>(0x53ea04) == 3) {
        syncProjection(view, displayView);
    }
    at<int>(view, 0x99c) = views::dispatch<int>(displayView, 0x70);
    return S_OK;
}

extern "C" HRESULT __fastcall CloseSceneView(P view, void *)
{
    HRESULT result = ReleaseViewDisplay(view, nullptr);
    if (FAILED(result)) return result;
    if (P scene = at<P>(view, 0x11c)) {
        views::invoke(0x4f2984, gameAbi::slot(gameSlot::mixer));
        auto release = game<void(__cdecl *)(P)>(gameEntry::freeGameObject);
        release(at<P>(view, 0x120));
        at<P>(view, 0x120) = nullptr;
        views::invoke(0x50c088, scene);
        release(scene);
        at<P>(view, 0x11c) = nullptr;
    }
    return S_OK;
}

extern "C" HRESULT __fastcall StoreViewPosition(P view, void *, P record)
{
    if (!record) return E_INVALIDARG;
    // The packed save record interleaves 16-bit coordinates with unaligned
    // 32-bit rotation values. Leave unrelated fields untouched.
    const float *pose = at<float[8]>(view, 0x928);
    at<short>(record, 0) = short(pose[0] * 16);
    at<short>(record, 2) = short(pose[2] * 16);
    at<short>(record, 4) = short(pose[1] * 16);
    at<short>(record, 8) = short(pose[3]);
    at<short>(record, 10) = short(pose[4]);
    at<short>(record, 12) = short(pose[7] * 16);
    at<int>(record, 14) = int(double(pose[6]) * 65535);
    at<int>(record, 18) = int(double(pose[5]) * 65535);
    if (P scene = at<P>(view, 0x11c)) {
        P animation = at<P>(scene, 0xc0);
        at<short>(record, 26) = animation ? views::invoke<short>(0x5115f3, animation) : 0;
    }
    return S_OK;
}

extern "C" void __fastcall SceneTriangleWeights(P view, void *, int x, int y, int first, float *out)
{
    P vertices = at<P>(at<P>(view, 0x118), 0x3b4) + 32 * first;
    float px = at<float>(vertices, 64) - x, py = at<float>(vertices, 68) - y;
    float sum = 0;
    for (int i = 0; i < 3; ++i, vertices += 32) {
        float dx = at<float>(vertices, 0) - x, dy = at<float>(vertices, 4) - y;
        // Each edge contributes the signed area opposite the third vertex.
        double area = double(px) * dy - double(py) * dx;
        out[(i+1)%3] = float(area);
        sum = float(sum + area);
        px = dx;
        py = dy;
    }
    out[3] = sum;
}

extern "C" int __fastcall PickScenePoint(P view, void *, int x, int y)
{
    if (!at<P>(view, 0x11c)) return -1;
    int left = at<int>(view, 0x97c), top = at<int>(view, 0x980);
    int width = at<int>(view, 0x988), height = at<int>(view, 0x984);
    if (x <= left || x >= left + width || y <= top || y >= top + height) return -1;
    if (at<int>(at<P>(view, 0x114), 8)) {
        x = (left + width / 2 + x) / 2;
        y = (top + height / 2 + y) / 2;
    }
    return views::invoke<int>(0x4f6898, view, x, y);
}

extern "C" void __fastcall ResetScenePlayback(P view, void *)
{
    controls::stopCamera(view);
    P scene = at<P>(view, 0x11c);
    if (!scene) return;
    for (int i = 0; i < at<int>(scene, 0x40); ++i)
        scenePlayback::mark(view, i, false);
    for (int i = at<int>(scene, 0x44); i < at<int>(scene, 0x40); ++i)
        views::invoke(0x4f9559, view, i, 0);
    at<int>(scene, 0x11c) = 0;
    if (P sequence = at<P>(scene, 0xc0)) at<int>(sequence, 0) = 0;
}

extern "C" int __fastcall ScenePolygonContains(P view, void *, int x, int y, int first, int count)
{
    if (count < 3) return 0;
    P vertex = at<P>(at<P>(view, 0x118), 0x3b4) + 32 * first;
    P previous = vertex + 32 * (count-1);
    double px = at<float>(previous, 0), py = at<float>(previous, 4);
    // These are convex clipped faces. The second crossing excludes the point.
    bool inside = false;
    for (int i = 0; i < count; ++i, vertex += 32) {
        double vx = at<float>(vertex, 0), vy = at<float>(vertex, 4);
        if ((y <= py) != (y <= vy) && x <= px + (y-py)*(vx-px)/(vy-py)) {
            if (inside) return 0;
            inside = true;
        }
        px = vx;
        py = vy;
    }
    return inside;
}

static bool transparentScenePoint(P view, int x, int y, int first, int id)
{
    if (id < 0 || !at<int>(view, 0x99c)) return false;
    P texture = scenePlayback::SceneVariant(view, nullptr, id);
    if (!texture || (texture[0x14] & 5) != 1) return false;
    int width = at<int>(texture, 0), height = at<int>(texture, 4);
    if (width <= 0 || height <= 0) return false;
    float weights[4];
    SceneTriangleWeights(view, nullptr, x, y, first, weights);
    if (!weights[3]) return false;
    P vertices = at<P>(at<P>(view, 0x118), 0x3b4) + first * 32;
    // Interpolate UVs in perspective. The common triangle area cancels.
    double u = 0, v = 0, depth = 0;
    for (int i = 0; i < 3; ++i) {
        P point = vertices + 32 * i;
        double w = double(weights[i]) * at<float>(point, 12);
        depth += w;
        u += w * at<float>(point, 24);
        v += w * at<float>(point, 28);
    }
    if (!depth) return false;
    u /= depth;
    v /= depth;
    if (at<int>(view, 0x990) == 3 && at<int>(vertices, 16)) {
        u /= width;
        v /= height;
    }
    if (!(u > 0 && v > 0 && u < 1 && v < 1)) return false;
    P displayView = at<P>(view, 0x114);
    int bits = views::dispatch<int>(displayView, 4);
    int pitch = 0;
    P pixels = views::dispatch<P>(displayView, 0x4c, id, &pitch);
    if (!pixels) return false;
    P row = pixels + int(v*height)*pitch;
    int column = int(u*width);
    bool clear = bits <= 8 ? row[column] == 0 :
        (bits == 15 || bits == 16) && at<short>(row, 2*column) ==
            *game<short *>(bits == 15 ? 0x55f1dc : 0x55f1e0);
    views::dispatch(displayView, 0x50, id);
    return clear;
}

extern "C" int __fastcall FindSceneObject(P view, void *, int x, int y)
{
    P projection = at<P>(view, 0x118);
    for (int i = at<int>(projection, 0x3c4)-1; i >= 0; --i) {
        int first = at<int *>(projection, 0x3bc)[i];
        int count = at<int *>(projection, 0x3c0)[i];
        if (!ScenePolygonContains(view, nullptr, x, y, first, count)) continue;
        P face = at<P *>(projection, 0x3c8)[i];
        // The extra reverse faces must not intercept the original click targets.
        if (at<regions::SceneFace>(face, 0).mode == regions::SceneFace::drawOnly) continue;
        if (!transparentScenePoint(view, x, y, first, at<short>(face, 6)))
            return at<int>(face, 8) & 0x7fff;
    }
    return -1;
}
