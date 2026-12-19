namespace listControl {
int rowAt(State &s, int relative)
{
    if (relative < 0) relative = 0;
    if (relative >= s.visible) relative = s.visible - 1;
    return s.top + relative;
}

void notify(P self)
{
    if (self[0x2c] & 1) views::dispatch(at<P>(self, 0x30), 0x18, self, 500);
}
}

extern "C" void __fastcall DragListSelection(P self, void *, int x, int y)
{
    using views::invoke;
    auto &s = listControl::state(self);
    auto bounds = at<raster::Region>(self, 0x14);
    if (!s.captured || !s.rowHeight || x < bounds.left || x > bounds.right) return;
    int row = (y - bounds.top - 1) / s.rowHeight;
    if (y < bounds.top || row >= s.visible) {
        if (!s.repeatTimer) {
            invoke(0x4c80db, puzzle::manager(), 100, 0, self);
            s.repeatTimer = 1;
        }
    } else if (s.repeatTimer) {
        listControl::stopTimer(self);
    }
    int index = listControl::rowAt(s, row);
    if (self[0x2f] & 0x40) {
        if (!s.selectOnMove || index < 0 || index >= s.count) return;
        P item = invoke<P>(0x4e3bef, self, index);
        at<int>(item, 4) ^= 1;
        s.selected += (item[4] & 1) ? 1 : -1;
        invoke(gameEntry::updateListRows, self, index, -1);
    } else {
        int previous = s.selection;
        s.selection = index >= s.count ? s.count - 1 : index;
        if (previous == s.selection) return;
        invoke(gameEntry::updateListRows, self, previous, -1);
    }
    listControl::notify(self);
}

extern "C" void __fastcall PressListControl(P self, void *, int x, int y)
{
    using views::invoke;
    using views::dispatch;
    auto bounds = at<raster::Region>(self, 0x14);
    if ((self[0x2f] & 0x80) && !buttonInput::inside(bounds, x, y)) {
        invoke(gameEntry::dropCapture, self);
        dispatch(self, 0xd4);
        P manager = puzzle::manager();
        P target = invoke<P>(gameEntry::findWindowAtPoint, manager, at<P>(manager, 4), x, y);
        if (!target) return;
        bool forward = target != at<P>(self, 0x30);
        dispatch(target, 0xac);
        if (forward) dispatch(target, 0x38, x, y);
        return;
    }
    if (self[0x2c] & 8) return;
    auto &s = listControl::state(self);
    if (!(self[0x2f] & 0x40)) {
        invoke(gameEntry::takeCapture, self, 1);
        s.captured = s.selectOnMove = 1;
        dispatch(self, 0x5c, x, y);
        s.selectOnMove = 0;
        return;
    }
    if (!s.rowHeight) return;
    int index = listControl::rowAt(s, (y - bounds.top - 1) / s.rowHeight);
    if (index < 0 || index >= s.count) return;
    auto selected = [self](int i) { return views::invoke<int>(0x4e5eea, self, i) != 0; };
    if (GetAsyncKeyState(VK_SHIFT) < 0) {
        int anchor = 0;
        while (anchor < s.count && !selected(anchor)) ++anchor;
        if (anchor == s.count || anchor == index) return;
        if (anchor > index) std::swap(anchor, index);
        for (int i = anchor; i <= index; ++i) invoke(0x4e5f3b, self, i);
    } else if (GetAsyncKeyState(VK_CONTROL) < 0) {
        invoke(selected(index) ? 0x4e5fa8 : 0x4e5f3b, self, index);
    } else {
        for (int i = 0; i < s.count; ++i)
            if (selected(i)) invoke(0x4e5fa8, self, i);
        invoke(0x4e5f3b, self, index);
    }
    dispatch(self, 0xb4);
    listControl::notify(self);
}

extern "C" void __fastcall ListNavigationKey(P self, void *, int key)
{
    using views::invoke;
    using views::dispatch;
    int &selected = at<int>(self, 0x88), &top = at<int>(self, 0x8c);
    int oldSelection = selected, oldTop = top;
    int count = at<int>(self, 0x84), rows = at<int>(self, 0x90);
    if ((key == VK_ESCAPE || key == VK_RETURN) && (self[0x2f] & 0x80)) {
        invoke(gameEntry::dropCapture, self);
        at<int>(self, 0xc4) = 0;
        dispatch(self, 0xd4);
        dispatch(at<P>(self, 0x30), 0x18, self, 501);
        dispatch(at<P>(self, 0x30), 0xac);
        return;
    }
    switch (key) {
    case VK_UP: case VK_DOWN: {
        int step = key == VK_UP ? -1 : 1;
        selected += step;
        if (self[0x2d] & 0x40) top += step;
        break;
    }
    case VK_PRIOR: selected -= rows-1; break;
    case VK_NEXT: selected += rows-1; break;
    case VK_HOME: selected = 0; break;
    case VK_END: selected = count-1; break;
    default:
        dispatch(at<P>(self, 0x30), 0x28, key);
        if (key == VK_ESCAPE && at<P>(puzzle::manager(), 0x10) == self)
            invoke(gameEntry::dropCapture, self);
        return;
    }
    if (selected < 0) selected = 0;
    if (selected >= count) selected = count-1;
    if (!invoke<int>(0x4e57cb, self, selected))
        top = top > selected ? selected : selected-rows+1;
    if (top > count-rows) top = count-rows;
    if (top < 0) top = 0;
    if (selected == oldSelection && top == oldTop) return;
    invoke(gameEntry::updateListRows, self, oldSelection, oldTop);
    invoke(0x4e5827, self);
    if ((self[0x2c] & 1) && !(self[0x2d] & 0x40))
        dispatch(at<P>(self, 0x30), 0x18, self, 500);
}
