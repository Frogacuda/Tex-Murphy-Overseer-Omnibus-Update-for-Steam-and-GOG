// Take the snapshot after entering the paint context, before drawing children.
__forceinline void Window::saveBackground()
{
    auto* target = paintManager()->start(this);
    background = target->snapshot(bounds);
    paintManager()->finish();
}

void Window::captureBackground()
{
    if (background) static_cast<CursorImage*>(background)->dispose(1);
    saveBackground();
}

void Window::Show()
{
    if (style & 2) return;
    if (!rootWindow && !background && restore) saveBackground();
    rootWindow = 1;
    Paint();
    painted = 1;
    for (auto* child = firstChild; child; child = child->nextSibling)
        child->Show();
}

void ComboBox::Show()
{
    if (style & 2) return;
    if (!rootWindow && !background && restore) saveBackground();
    rootWindow = 1;
    Paint();
}

void Window::OnRefresh(int redraw)
{
    focusTransitionState = 1;
    if (rootWindow) {
        if (background) static_cast<CursorImage*>(background)->dispose(1);
        background = nullptr;
        if (restore) saveBackground();
        painted = 0;
        if (redraw) Paint();
        painted = 1;
    }
    for (auto* child = firstChild; child; child = child->nextSibling)
        child->OnRefresh(1);
}

class ScreenCapture {
    unsigned reserved[13];
    int enabled;
    CursorImage* image;
    Rect region;
public:
    void Update();
};

void ScreenCapture::Update()
{
    if (image) {
        image->dispose(1);
        image = nullptr;
    }
    if (enabled == 1) {
        auto* target = paintManager()->start(windowManager->Root());
        image = static_cast<CursorImage*>(target->snapshot(region));
        paintManager()->finish();
    }
}
