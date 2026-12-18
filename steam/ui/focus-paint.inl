void Button::OnSetFocus()
{
    if (!focusTransitionState) return;
    parent->ClearEnterKeyDefault();
    if (!IsVisible() && !(drawFlags & 0x10)) return;
    if (!depressed) Draw(1);
    parent->ClearEnterKeyDefault();
}

void Button::OnLooseFocus(int restoreDefault)
{
    if (!focusTransitionState) return;
    if (!(drawFlags & 0x10)) Draw(1);
    if (!(windowManager->InFocus()->style & 0x2000) && restoreDefault)
        parent->SetEnterKeyToDefault();
}

void Dialog::OnLBUp(int x, int y)
{
    if (!dragging) return;
    dragging = 0;
    ReleaseFocus();
    if (restoreCapture) CaptureFocus(0);
    OnMouseMove(x, y);
    dragBorder(dragArea);
    Move(dragArea.left, dragArea.top);
}

void Window::clearPanel(Window* panel)
{
    auto* target = reinterpret_cast<Canvas*>(paintManager()->start(nullptr));
    target->fill = 1;
    unsigned black;
    target->operations->color(target, &black, 0, 0, 0);
    auto area = panel->bounds;
    target->rectangle(area.left, area.top, area.right, area.bottom);
    paintManager()->finish();
}

void Window::ClearWindow()
{
    auto* target = reinterpret_cast<Canvas*>(paintManager()->start(nullptr));
    target->fill = 1;
    unsigned black;
    target->operations->packedColor(target, &black, 0);
    target->rectangle(bounds.left, bounds.top, bounds.right, bounds.bottom);
    paintManager()->finish();
}

// The remaining effect of the old random input test is advancing the RNG.
void WinMan::DoMonkey()
{
    if (gameRandom() % 30 == 1) gameRandom();
}
