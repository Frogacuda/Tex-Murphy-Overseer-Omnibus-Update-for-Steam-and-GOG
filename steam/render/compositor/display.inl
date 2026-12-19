struct Display
{
    SubtitleLayer subtitles;
    VoiceLayer narration;
    GameplayPacer pacer;
    DragOverlay drag;
    std::vector<Pixel> dragIcon, dragPointer, panelPixels;
    UiSprite slidingPanel{}, tip{}, tipLabel{};
    uint64_t panelRevision = 0;
    std::vector<Pixel> tipPixels, tipInk;
    P tipOwner{};
    P outlineOwner{};
    Rect outline{};
    Gpu gpu;
    UiEllipses actionPlates{};
    P plateOwner{};
    ~Display()
    {
        gpu.disconnect();
    }
    MovieFit movie;
    std::unique_ptr<dvd::Stream> player;
    HWND window = nullptr;
    unsigned w = 0, h = 0;
    P video = nullptr;
    // WinMan keeps aliases to the pixels and builds row tables once.
    // Never swap or resize either canvas while it is published.
    std::vector<Pixel> primary, back;
    void publish()
    {
        if (heldPuzzle) resetBackdrop();
        std::copy(back.begin(), back.end(), primary.begin());
    }
    Map map;
    std::array<Image, 256> images;
    CanvasPlane plane;
    std::vector<Pixel> layer;
    Rect camera{};
    bool inFrame = false, hasScene = false, busy = false;
    RECT cursorClip{}; // Optional puzzle bounds, independent of OS focus.
    // An empty logical rectangle can still mean Windows is confining the
    // pointer to the client. Recompute that physical clip after mode changes.
    bool clipClient = false;
    bool wantsClip() const { return clipClient || cursorClip.right; }
    RECT clientLimits(RECT client) const;
    BOOL applyClip() const;
    bool inactive = false, focusApplied = true, changingFocus = false;
    unsigned flips = 0;
    ULONGLONG last = 0;
    WNDPROC original = nullptr;
    std::vector<Pixel> backdrop;
    bool heldPuzzle = false;
    bool examine = false, puzzle = false;
    unsigned inputWidth() const { return puzzle ? 640 : w; }
    unsigned inputHeight() const { return puzzle ? 480 : h; }
    Rect bounds() const
    {
        auto width = gpu.clientW ? gpu.clientW : gpu.width;
        auto height = gpu.clientH ? gpu.clientH : gpu.height;
        if (!examine || puzzle)
            return fit(width, height, inputWidth(), inputHeight());
        auto r = fit(width, height, 640, 480);
        float scale = r.h / 480;
        return {r.x - ((w - 640) / 2) * scale, r.y - ((h - 480) / 2) * scale, w * scale, h * scale};
    }
    bool roomUI = false, immediate = false;
    float wheelDegrees = 0;
    bool roomInput() const
    {
        return hasScene && roomUI && !inactive && !changingFocus && !menu && !examine && !puzzle &&
               backdrop.empty() && !movie.active && held.empty();
    }
    bool wheel(WPARAM wp)
    {
        if (!roomInput())
            return false;
        // Keep fractional deltas from precision wheels and touchpads.
        wheelDegrees += GET_WHEEL_DELTA_WPARAM(wp) * (4.f / WHEEL_DELTA);
        return true;
    }
    Screen screen() const
    {
        return {w, h};
    }
    bool menu = false;
    void resetBackdrop()
    {
        heldPuzzle = false;
        backdrop.clear();
        gpu.titleView.Reset();
        gpu.titleImage.Reset();
        still = false;
        menu = false;
    }
    // Script narration can outlive the modal window. Retain the artwork
    // at its native size and leave the full-width surface for new overlays.
    template<class Row> void retainArtwork(Row row, unsigned x, unsigned y, bool fromPuzzle)
    {
        resetBackdrop();
        heldPuzzle = fromPuzzle;
        menu = !fromPuzzle;
        backdrop.resize(640 * 480);
        for (unsigned line = 0; line < h; ++line)
        {
            auto pixels = row(line);
            if (line >= y && line < y + 480)
                std::transform(pixels + x, pixels + x + 640, backdrop.begin() + (line - y) * 640,
                               [](Pixel p) { return p == transparent ? 0u : rgba(p, false); });
            std::fill_n(pixels, w, transparent);
        }
    }
    // WinMan keeps row pointers into primary. Isolate the dialog pixels
    // in place and leave the decoder and its last picture untouched.
    bool enterFilmMenu(std::vector<Pixel> &saved)
    {
        if (menu || puzzle || examine || !backdrop.empty() || primary.empty() ||
            (!movie.active && held.empty()))
            return false;
        saved = primary;
        menu = true;
        std::fill(primary.begin(), primary.end(), transparent);
        return true;
    }
    void leaveFilmMenu(const std::vector<Pixel> &saved)
    {
        // A new scene or movie owns its own surface after resetBackdrop.
        if (!menu || !backdrop.empty() || saved.size() != primary.size())
            return;
        std::copy(saved.begin(), saved.end(), primary.begin());
        menu = false;
    }
    // Snap to a physical pixel inside the requested logical cell. Rounding
    // the cell edge down made a collision warp feed back as another move.
    static LONG cellEdge(LONG cell, float origin, float span, unsigned count)
    {
        return LONG(std::ceil(double(origin) + double(cell) * span / count));
    }
    void setCursorClip(RECT r)
    {
        clipClient = true;
        // WinMan restores a cached screen rectangle on activation, even
        // when a puzzle had called ClipTo directly. Keep the live capture.
        if (r.left <= 0 && r.top <= 0 && r.right >= LONG(inputWidth()) - 1 && r.bottom >= LONG(inputHeight()) - 1)
        {
            if (!changingFocus)
                cursorClip = {};
            return;
        }
        // FlashBoard uses equal endpoints to hold the pointer still.
        r.left = std::clamp(r.left, 0L, LONG(inputWidth()) - 1);
        r.top = std::clamp(r.top, 0L, LONG(inputHeight()) - 1);
        r.right = std::clamp(r.right, r.left + 1, LONG(inputWidth()));
        r.bottom = std::clamp(r.bottom, r.top + 1, LONG(inputHeight()));
        cursorClip = r;
    }
    POINT logical(POINT p) const
    {
        auto r = bounds();
        RECT clip = cursorClip.right ? cursorClip : RECT{0, 0, LONG(inputWidth()), LONG(inputHeight())};
        // Apply the same limits to queued events and polling.
        return {std::clamp(LONG((double(p.x) - r.x) * inputWidth() / r.w), clip.left, clip.right - 1),
                std::clamp(LONG((double(p.y) - r.y) * inputHeight() / r.h), clip.top, clip.bottom - 1)};
    }
    POINT physical(POINT p) const
    {
        auto r = bounds();
        // If a downscaled first cell contains no pixel, use its outer
        // neighbour. The logical clamp maps that pixel back to the edge.
        auto axis = [](LONG value, LONG lower, float origin, float span, unsigned count) {
            LONG first = cellEdge(value, origin, span, count);
            if (value == lower && first == cellEdge(value + 1, origin, span, count))
                --first;
            return first;
        };
        return {axis(p.x, cursorClip.left, r.x, r.w, inputWidth()), axis(p.y, cursorClip.top, r.y, r.h, inputHeight())};
    }
    std::array<Pixel, 4096> span{};
    GameplayPacer::Tick lastPaint = 0;
    bool cursorDirty = false;
    // Coalesce high-rate input without waiting for the periodic redraw
    // or blocking the message pump on a second vertical blank.
    void paintUI(bool moved = false)
    {
        if (inactive || changingFocus || !window || inFrame || busy ||
            (movie.active && !menu && (!player || player->mode() == 0x20e)))
            return;
        cursorDirty |= moved;
        pacer.ensure(window);
        auto now = GameplayPacer::now();
        if (now - lastPaint < pacer.paintInterval())
            return;
        lastPaint = now;
        immediate = true;
        present(false);
        immediate = false;
    }
    MovieWake pulse;
    ULONGLONG nextIdleReset = 0;
    bool watchingMovie(HWND foreground) const
    {
        return window && window == foreground && !inactive && !changingFocus && !menu && !examine && !puzzle &&
               backdrop.empty() && !still && movie.active && player && player->mode() == 0x20e && !IsIconic(window);
    }
    bool suppressIdleCommand(WPARAM command, HWND foreground) const
    {
        return (command & 0xfff0) == SC_SCREENSAVE && watchingMovie(foreground);
    }
    void movieProgress()
    {
        // A periodic idle reset expires naturally on pause, skip, loss of
        // focus or a stalled decoder. Never change the system power plan.
        const auto now = GetTickCount64();
        if (now < nextIdleReset)
            return;
        if (watchingMovie(GetForegroundWindow()))
        {
            SetThreadExecutionState(ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED);
            nextIdleReset = now + 10000;
        }
    }
    std::vector<Pixel> held;
    MovieFit heldFit{};
    bool still = false;
    template <class Row> void holdStill(Row row)
    {
        resetBackdrop();
        held.resize(720 * 480);
        for (int y = 0; y < 480; y++)
        {
            auto pixels = row(y);
            for (int x = 0; x < 720; x++)
                held[y * 720 + x] = dvd::gradeStill(rgba(pixels[x], false));
        }
        heldFit = {true, false};
        still = true;
    }
    void captureFilm()
    {
        if (still || !movie.active || !player)
            return;
        const bool previous = !held.empty();
        held.resize(720 * 480);
        if (player->draw(held.data(), 720))
            heldFit = movie;
        else if (!previous)
            held.clear();
    }
    void retain()
    {
        pulse.stop();
        captureFilm();
        movie.active = false;
    }
    // The bridge owns the picture. A game paint, pause or close changes only
    // the UI plane until the next decoded image or a return to the room.
    void composite(const Pixel *source = nullptr)
    {
        bool overlay = !puzzle && !examine && backdrop.empty() && !menu;
        bool film = overlay && !held.empty();
        bool room = overlay && hasScene && !film && !movie.active;
        roomUI = plane.update(source ? source : layer.data(), w, h, room, film);
        if (!roomUI) wheelDegrees = 0;
        UiOverlays overlays;
        if (!inactive && outlineOwner) overlays.outline = outline;
        overlays.panel = slidingPanel;
        if (tipOwner && !inactive) {
            overlays.tip = tip;
            overlays.tipLabel = tipLabel;
        }
        if (drag.item && !puzzle && !examine && !film)
            drag.prepare(overlays, dragIcon, dragPointer);
        gpu.compose(plane.pixels.data(), w, h, roomUI, film ? &heldFit : nullptr, film ? held.data() : nullptr, immediate,
                    backdrop.empty() ? nullptr : backdrop.data(), examine, puzzle, heldPuzzle,
                    film && movieDialog && !subtitles.ink.empty() ? subtitles.ink.data() : nullptr,
                    narration.plane(), &plane.damage,
                    roomUI && plateOwner ? &actionPlates : nullptr, overlays);
    }
    P movieDialog = nullptr;
    bool drawingCaptions = false;
    bool syncCaptions();
    void pump()
    {
        if (!player || busy || drawingCaptions || !movie.active)
            return;
        try
        {
            bool picture = player->tick();
            if (picture) movieProgress();
            if (syncCaptions() || picture)
                present(false);
            if (player && player->mode() == 0x20d)
                retain();
        }
        catch (const std::exception &e)
        {
            pulse.stop();
            report("DVD playback error: %s", e.what());
            movie.active = false;
            player.reset();
        }
    }
    bool restoreExclusive = false, deviceLost = false;
    ULONGLONG retryAt = 0;
    bool recoverDisplay();
    void graphicsError(HRESULT hr)
    {
        if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET ||
            (gpu.dev && FAILED(gpu.dev->GetDeviceRemovedReason())))
            deviceLost = true;
    }
    void present(bool frame)
    {
        if (busy || inactive || changingFocus || primary.empty() || !window || IsIconic(window))
            return;
        busy = true;
        try
        {
            if ((deviceLost || restoreExclusive) && !recoverDisplay())
            {
                busy = false;
                return;
            }
            captureFilm();
            composite(primary.data());
            if (frame && flips++ < 3)
                report("world flip %u overlay key %u", flips, roomUI);
            cursorDirty = false;
            last = GetTickCount64();
        }
        catch (HRESULT hr)
        {
            if (!deviceLost) diagnostics::log("Presentation failed %08lx",hr);
            graphicsError(hr);
            report("present %08lx", hr);
        }
        catch (...)
        {
            report("present exception");
        }
        busy = false;
    }
};
std::unique_ptr<Display> display;
