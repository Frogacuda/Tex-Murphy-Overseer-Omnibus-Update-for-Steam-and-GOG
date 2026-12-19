extern "C" BOOL WINAPI GetPoint(POINT *p)
try
{
    if (!GetCursorPos(p))
        return FALSE;
    if (display && display->window)
    {
        ScreenToClient(display->window, p);
        *p = display->logical(*p);
    }
    return TRUE;
}
OV_FAILURE(0)
extern "C" BOOL WINAPI SetPoint(int x, int y)
try
{
    POINT p{x, y};
    if (display && display->window)
    {
        if (display->cursorClip.right && (display->inactive || GetForegroundWindow() != display->window))
            return FALSE;
        p = display->physical(p);
        RECT client{};
        if (!GetClientRect(display->window, &client) || !client.right || !client.bottom)
            return FALSE;
        p.x = std::clamp(p.x, 0L, client.right - 1);
        p.y = std::clamp(p.y, 0L, client.bottom - 1);
        ClientToScreen(display->window, &p);
    }
    return SetCursorPos(p.x, p.y);
}
OV_FAILURE(0)
extern "C" BOOL WINAPI Confine(const RECT *r)
try
{
    if (!display || !display->window || !display->w || !display->h)
        return ClipCursor(r);
    auto &d = *display;
    // Null temporarily releases Windows capture during task switching.
    if (!r)
    {
        if (!d.changingFocus) d.clipClient = false;
        return ClipCursor(nullptr);
    }
    d.setCursorClip(*r);
    if (r != &d.cursorClip && !d.changingFocus)
        report("Cursor limits %ld %ld %ld %ld client %u x %u", r->left, r->top, r->right, r->bottom,
               d.gpu.clientW, d.gpu.clientH);
    return d.applyClip();
}
OV_FAILURE(0)
RECT Display::clientLimits(RECT rect) const
{
    if (cursorClip.right)
    {
        auto c = cursorClip;
        auto a = physical({c.left, c.top}), b = physical({c.right, c.bottom});
        auto lastPixel = physical({c.right - 1, c.bottom - 1});
        b.x = std::max(b.x, lastPixel.x + 1);
        b.y = std::max(b.y, lastPixel.y + 1);
        // A downscaled window can collapse a one-cell lock to zero pixels.
        rect.left = std::clamp(a.x, 0L, rect.right - 1);
        rect.top = std::clamp(a.y, 0L, rect.bottom - 1);
        rect.right = std::clamp(b.x, rect.left + 1, rect.right);
        rect.bottom = std::clamp(b.y, rect.top + 1, rect.bottom);
    }
    return rect;
}
BOOL Display::applyClip() const
{
    if (!wantsClip() || inactive || GetForegroundWindow() != window || IsIconic(window))
        return TRUE;
    RECT rect{};
    if (!GetClientRect(window, &rect) || !rect.right || !rect.bottom)
        return FALSE;
    rect = clientLimits(rect);
    MapWindowPoints(window, nullptr, reinterpret_cast<POINT *>(&rect), 2);
    return ClipCursor(&rect);
}
