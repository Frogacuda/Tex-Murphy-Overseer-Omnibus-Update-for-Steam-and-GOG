// An unchanged parent stops recursion. Notify children before their parent.
void Window::Enable()
{
    if (!(style & 8)) return;
    for (Window* child = firstChild; child; child = child->nextSibling)
        child->Enable();
    style &= ~8ul;
    OnEnable();
}

void Window::Disable()
{
    if (style & 8) return;
    for (Window* child = firstChild; child; child = child->nextSibling)
        child->Disable();
    style |= 8;
    OnDisable();
}

void Window::hideAndDisable(int value)
{
    Hide(value);
    MakeHidden();
    Disable();
}

void Window::enableAndRefresh(int redraw)
{
    Enable();
    MakeUnhidden();
    if (redraw) OnRefresh(1);
}

void WinMan::SetCursor(int id) { cursor->select(id); }
void WinMan::SetCursor(MouseCursor* image) { cursor->select(image); }

void CursorPresentation::Hide(int level, int mode)
{
    if (hideLevel >= 1) {
        hideLevel = 1;
        hideOnce(mode);
    }
    if (level <= 0) hideLevel = level;
}

void CursorPresentation::Show(int level)
{
    if (hideLevel < 1) {
        hideLevel = 0;
        showOnce();
    }
    if (level >= 1) hideLevel = level;
}

void CursorPresentation::ClipToScreen()
{
    ClipTo(0, 0, int(unsigned(screen->width) - 1), int(unsigned(screen->height) - 1));
}

void MouseCursor::copyState(const unsigned* data)
{
    // The first twelve words describe an image without its frame table.
    memcpy(this, data, 12 * sizeof(unsigned));
    reserved134 = 0;
    owner = -1;
}

void CursorPresentation::GetCursor(MouseCursor* out) { out->copyState(state); }

void PuzzlePressDialog::press(int x, int y)
{
    if (!blocked) Dialog::OnLBDown(x, y);
}

void WinMan::SetCursor(void* handle) { cursor->setHandle(handle); }
void WinMan::GetCursor(MouseCursor* out) { cursor->GetCursor(out); }
Window* WinMan::InWindow(int x, int y) { return InWindow(root, x, y); }
