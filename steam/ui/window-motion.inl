void Window::Move(int x, int y)
{
    const unsigned dx = unsigned(x) - bounds.left;
    const unsigned dy = unsigned(y) - bounds.top;
    if (!dx && !dy) return;
    const bool visible = rootWindow != 0;
    if (visible) Hide(1);
    ChangePosition(x, y);
    for (Window* child = firstChild; child; child = child->nextSibling)
        child->Move(int(child->bounds.left + dx), int(child->bounds.top + dy));
    if (visible) Show();
}

// Dialog layout translates the entire subtree without per-child repaint.
void Dialog::MovePosition(Window* target, int dx, int dy)
{
    Window* child = target->FirstChild();
    Rect rect = target->WindowRect();
    target->ChangePosition(int(unsigned(rect.left) + dx), int(unsigned(rect.top) + dy));
    for (; child; child = child->NextSibling())
        MovePosition(child, dx, dy);
}

struct MovingPanel {
    char prefix[0xb4];
    Rect anchor;
    void Move(int, int);
};
void MovingPanel::Move(int x, int y)
{
    anchor.right = int(unsigned(anchor.right) + x - anchor.left);
    anchor.bottom = int(unsigned(anchor.bottom) + y - anchor.top);
    anchor.left = x;
    anchor.top = y;
    reinterpret_cast<Window*>(this)->Window::Move(x, y);
}

void CursorPresentation::ResetClip()
{
    clipBounds.left = clipBounds.top = 0;
    clipBounds.bottom = int(unsigned(screen->height) - 1);
    clipBounds.right = int(unsigned(screen->width) - 1);
    ClipTo(clipBounds.left, clipBounds.top, clipBounds.right, clipBounds.bottom);
}
