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
    Page page = Page::Interface;
    ViewSpace view() const { return content(page,w,h); }
    Projection input() const { return gpu.presentation().client(view()); }
    bool roomUI = false, immediate = false;
    float wheelDegrees = 0;
    bool roomInput() const
    {
        return hasScene && roomUI && !inactive && !changingFocus && !menu && page == Page::Interface &&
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
        constexpr auto art=native::ViewSpace::original();
        backdrop.resize(art.w * art.h);
        for (unsigned line = 0; line < h; ++line)
        {
            auto pixels = row(line);
            if (line >= y && line < y + art.h)
                std::transform(pixels + x, pixels + x + art.w, backdrop.begin() + (line - y) * art.w,
                               [](Pixel p) { return p == transparent ? 0u : rgba(p, false); });
            std::fill_n(pixels, w, transparent);
        }
    }
    // WinMan keeps row pointers into primary. Isolate the dialog pixels
    // in place and leave the decoder and its last picture untouched.
    bool enterFilmMenu(std::vector<Pixel> &saved)
    {
        if (menu || page != Page::Interface || !backdrop.empty() || primary.empty() ||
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
    void setCursorClip(RECT r)
    {
        clipClient = true;
        const auto space = view();
        // WinMan restores a cached screen rectangle on activation, even
        // when a puzzle had called ClipTo directly. Keep the live capture.
        if (r.left <= space.x && r.top <= space.y && r.right >= LONG(space.x+space.w) - 1 && r.bottom >= LONG(space.y+space.h) - 1)
        {
            if (!changingFocus)
                cursorClip = {};
            return;
        }
        // FlashBoard uses equal endpoints to hold the pointer still.
        auto layout=input();
        auto x=layout.horizontal().constrain(r.left,r.right);
        auto y=layout.vertical().constrain(r.top,r.bottom);
        cursorClip={x.first,y.first,x.end,y.end};
    }
    POINT logical(POINT p) const
    {
        const auto layout = input();
        POINT result{layout.horizontal().logical(p.x), layout.vertical().logical(p.y)};
        if (cursorClip.right) {
            result.x = std::clamp(result.x,cursorClip.left,cursorClip.right-1);
            result.y = std::clamp(result.y,cursorClip.top,cursorClip.bottom-1);
        }
        return result;
    }
    POINT physical(POINT p) const
    {
        const auto layout = input();
        return {layout.horizontal().physical(p.x,cursorClip.left),
                layout.vertical().physical(p.y,cursorClip.top)};
    }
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
        return window && window == foreground && !inactive && !changingFocus && !menu && page == Page::Interface &&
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
        bool overlay = page == Page::Interface && backdrop.empty() && !menu;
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
        if (drag.item && page == Page::Interface && !film)
            drag.prepare(overlays, dragIcon, dragPointer);
        gpu.compose(plane.pixels.data(), w, h, roomUI, film ? &heldFit : nullptr, film ? held.data() : nullptr, immediate,
                    backdrop.empty() ? nullptr : backdrop.data(), page, heldPuzzle,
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

// The window service can outlive Display during shutdown. Keep its
// borrowed board record alive until the service or the page releases it.
raster::CanvasView boardCanvas;

// Preserve the caller's input limits across modal views, including early returns.
class PageScope {
    Display &owner;
    Page previous;
    RECT clip;
    bool confine, active=true;
    P manager;
    bool board;
public:
    PageScope(Display &d, Page page)
        : owner(d), previous(d.page), clip(d.cursorClip), confine(d.clipClient),
          manager(gameAbi::slot(gameSlot::windows)), board(page==Page::Board)
    {
        const auto space=content(page,d.w,d.h);
        if (board && (!manager || !boardCanvas.attach(gameView::windows(manager).screen,space.w,space.h))) {
            active=false;
            return;
        }
        d.page=page;
        d.cursorClip={};
        if (d.wantsClip()) d.applyClip();
        else if (clip.right && GetForegroundWindow()==d.window) ClipCursor(nullptr);
    }
    PageScope(const PageScope &)=delete;
    bool valid() const {
        return active && display.get()==&owner && (!board ||
               (gameAbi::slot(gameSlot::windows)==manager && boardCanvas.active(gameView::windows(manager).screen)));
    }
    void restore() {
        if (!active) return;
        active=false;
        if (board && gameAbi::slot(gameSlot::windows)==manager)
            boardCanvas.detach(gameView::windows(manager).screen);
        if (display.get()!=&owner) return;
        owner.page=previous;
        owner.cursorClip=clip;
        owner.clipClient=confine;
        if (owner.wantsClip()) owner.applyClip();
        else if (GetForegroundWindow()==owner.window) ClipCursor(nullptr);
    }
    ~PageScope() { restore(); }
};
