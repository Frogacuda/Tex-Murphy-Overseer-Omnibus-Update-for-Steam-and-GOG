__forceinline bool Window::acceptFocus()
{
    return (style & 0x400) && IsVisible() && !(style & (8 | 2)) && WantFocus() && SetFocus();
}

void Window::NextFocus()
{
    Window* fallback = nullptr;
    auto* current = windowManager->InFocus();
    while (current && current != fallback) {
        if (!fallback && current != windowManager->InFocus()) fallback = current;
        if (current->nextSibling) current = current->nextSibling;
        else if (current->parent && current != current->parent->firstChild)
            current = current->parent->firstChild;
        else {
            windowManager->Root()->SetFocus();
            return;
        }
        if (current == windowManager->InFocus()) break;
        if (current && current->acceptFocus()) return;
    }
    if (fallback) fallback->SetFocus();
}

void Window::PrevFocus()
{
    auto* current = windowManager->InFocus();
    while (current) {
        if (current->prevSibling) current = current->prevSibling;
        else if (current->parent && current != current->parent->lastChild)
            current = current->parent->lastChild;
        else {
            windowManager->Root()->SetFocus();
            return;
        }
        if (current == windowManager->InFocus()) return;
        if (current && current->acceptFocus()) return;
    }
}

int Window::SetFocus()
{
    auto* owner = windowManager->FocusCapture();
    if (owner && !withinCapture(owner)) return 0;
    auto* old = windowManager->InFocus();
    if (old != this) {
        windowManager->SetFocus(this);
        if (old) old->OnLooseFocus(Type() != 4);
        OnSetFocus();
    }
    return 1;
}

void Window::placePanel(unsigned x, unsigned y, unsigned width, unsigned height)
{
    const bool visible = IsVisible() != 0;
    if (visible) Hide(0);
    Move(x, y);
    Size(x + width, y + height, 1);
    if (visible) Show();
}
