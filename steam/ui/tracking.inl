// Radio buttons and checkboxes use opposite field order for tracking and
// pressed. Both redraw only when the pointer crosses an inclusive edge.
void Radio::OnMouseMove(int x, int y)
{
    if (!tracking) return;
    int inside = insideBounds(x, y);
    if (pressed != inside) {
        pressed = inside;
        Draw();
    }
}

void Checkbox::OnMouseMove(int x, int y)
{
    if (!tracking) return;
    int inside = insideBounds(x, y);
    if (pressed != inside) {
        pressed = inside;
        Draw();
    }
}

void Radio::OnLBDown(int, int)
{
    if (state || (style & 8) || !IsVisible()) return;
    pressed = tracking = 1;
    CaptureFocus(0);
    Draw();
}

void Checkbox::OnLBDown(int, int)
{
    if (!IsVisible()) return;
    if (style & 8) {
        commandTarget()->OnCommand(this, 0xca);
        return;
    }
    CaptureFocus(0);
    pressed = tracking = 1;
    Draw();
}

void Checkbox::OnHotKey()
{
    if (tracking || (style & 0x0a)) return;
    checked = !checked;
    Draw();
    commandTarget()->OnCommand(this, checked ? 0xc8 : 0xc9);
}

// The visible page is included in the upper bound of the range.
static __forceinline int scrollPosition(int value, int minimum, int maximum, int page)
{
    int last = int(unsigned(maximum) - unsigned(page));
    if (value > last) value = last;
    return value < minimum ? minimum : value;
}

int VScroll::setPosition(int value)
{
    int old = position;
    position = value = scrollPosition(value, minimum, maximum, page);
    if (position != old) Paint();
    return value;
}

int HScroll::setPosition(int value)
{
    int old = position;
    position = value = scrollPosition(value, minimum, maximum, page);
    if (position != old) Paint();
    return value;
}

void ListBox::Select(int index)
{
    auto row = GetItem(index);
    if (IsItemSelected(index) || !row) return;
    selectedCount = int(unsigned(selectedCount) + 1);
    row->flags |= selected;
    UpdatePaint(index, -1);
}

void ListBox::Deselect(int index)
{
    auto row = GetItem(index);
    if (!IsItemSelected(index) || !row) return;
    selectedCount = int(unsigned(selectedCount) - 1);
    row->flags &= ~selected;
    UpdatePaint(index, -1);
}

int ListBox::SetTopItem(int index)
{
    int previous = topItem;
    int last = int(unsigned(count) - unsigned(visibleItems));
    topItem = index > last ? last : index;
    if (topItem < 0) topItem = 0;
    if (previous != index) UpdatePaint(-1, previous);
    SetScroll();
    return previous;
}

void ListBox::ShowCurSel()
{
    if (currentSelection < 0) return;
    int previous = topItem;
    if (topItem > currentSelection) topItem = currentSelection;
    else if (int(unsigned(topItem) + visibleItems - 1) < currentSelection)
        topItem = int(unsigned(currentSelection) - visibleItems + 1);
    UpdatePaint(currentSelection, previous);
    SetScroll();
}

void ListBox::OnCommand(Window*, int command)
{
    if (command != 0x190) return;
    int previous = topItem;
    topItem = reinterpret_cast<int*>(scrollBar)[0xc8 / 4];
    if (topItem != previous) UpdatePaint(-1, previous);
}

void ListBox::ShowForCombo()
{
    if (!(style & 0x80000000u)) return;
    if ((currentSelection >= 0 && topItem > currentSelection) ||
        int(unsigned(topItem) + visibleItems - 1) < currentSelection) {
        topItem = topItem > currentSelection ? currentSelection :
            int(unsigned(currentSelection) - visibleItems + 1);
        SetScroll();
    }
    ShowHidden();
    CaptureFocus(0);
    comboCaptured = 0;
}

void ListBox::removeRow(int index)
{
    if (index < 0 || index >= count) return;
    if (selectedCount > 0 && IsItemSelected(index)) --selectedCount;
    moveItemBytes(offsets + index, offsets + index + 1, (count - index - 1) * sizeof(int));
    if (currentSelection > index) --currentSelection;
    else if (currentSelection == index) currentSelection = -1;
    --count;
    int lastTop = count > visibleItems ? count - visibleItems : 0;
    if (topItem > lastTop) topItem = lastTop;
    if (scrollBar) SetScroll();
}

// Both scrollbars use Up/Down and Page Up/Down as single steps.
static __forceinline int scrollStep(int key)
{
    if (key == 0x21 || key == 0x26) return -1;
    if (key == 0x22 || key == 0x28) return 1;
    return 0;
}

void HScroll::OnKeyDown(int key)
{
    int step = scrollStep(key);
    if (!step || !IsEnabled()) {
        Parent()->OnKeyDown(key);
        return;
    }
    setPosition(int(unsigned(position) + step));
    Parent()->OnCommand(this, 400);
}

void VScroll::OnKeyDown(int key)
{
    int step = scrollStep(key);
    if (!step || !IsEnabled()) {
        Parent()->OnKeyDown(key);
        return;
    }
    setPosition(int(unsigned(position) + step));
    Parent()->OnCommand(this, 400);
}

void HScroll::SetRange(int first, int last, int visible)
{
    int oldMinimum = minimum, oldMaximum = maximum;
    int oldPage = page, oldPosition = position;
    minimum = first < last ? first : last;
    maximum = int(unsigned(first < last ? last : first) + 1);
    int span = int(unsigned(maximum) - unsigned(minimum));
    page = visible < span ? visible : span;
    // Range setup historically allows one extra position before tracking.
    int limit = int(unsigned(maximum) - unsigned(page) + 1);
    if (position < minimum) position = minimum;
    if (position > limit) position = limit;
    if (oldMinimum != minimum || oldMaximum != maximum || oldPage != page || oldPosition != position)
        Paint();
}
