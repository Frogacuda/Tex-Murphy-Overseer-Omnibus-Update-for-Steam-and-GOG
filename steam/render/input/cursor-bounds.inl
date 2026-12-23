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
    const auto layout = input();
    const auto &v = layout.view;
    RECT c = cursorClip.right ? cursorClip :
        RECT{v.x,v.y,LONG(v.x+v.w),LONG(v.y+v.h)};
    auto x=layout.horizontal().capture(c.left,c.right,rect.right);
    auto y=layout.vertical().capture(c.top,c.bottom,rect.bottom);
    rect={x.first,y.first,x.end,y.end};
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
