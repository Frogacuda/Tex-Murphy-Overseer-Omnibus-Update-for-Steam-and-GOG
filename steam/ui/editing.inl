void Entry::OnLBDown(int x, int)
{
    commandTarget()->OnCommand(this, 0x25a);
    captured = 1;
    CaptureFocus(0);
    int position = int(unsigned(x) - leftEdge() - 4 + cursor);
    caret = anchor = indexAt(position);
    repaintEntry();
    Paint();
    DrawCursor();
}

void Entry::MakeCursorVisible()
{
    int x = CharXPos(caret);
    if (cursor > x) cursor = x;
    unsigned available = IntegerMagnitude(int(unsigned(rightEdge()) - leftEdge())) - 7;
    if (int(cursor + available) < x) cursor = int(x - available);
}

void Entry::FlushCursorRight()
{
    int x = CharXPos(caret);
    unsigned width = IntegerMagnitude(int(unsigned(rightEdge()) - leftEdge()));
    cursor = int(width - 7) > x ? 0 : int(x - width - 9);
}

int Entry::ClearSelection()
{
    char* buffer = const_cast<char*>(GetText());
    if (anchor == caret) return 0;
    int start = anchor < caret ? anchor : caret;
    int end = anchor < caret ? caret : anchor;
    // The ranges overlap, and the terminator is part of the move.
    while ((buffer[start++] = buffer[end++]) != 0) {}
    length = 0;
    while (buffer[length]) ++length;
    anchor = caret = anchor < caret ? anchor : caret;
    FlushCursorRight();
    repaintEntry();
    return 1;
}

void Entry::BackSpace(int position)
{
    if (position <= 0 || position > length) return;
    char* text = const_cast<char*>(GetText());
    moveItemBytes(text + position - 1, text + position, length - position);
    --length;
    anchor = caret = position - 1;
    text[length] = 0;
    repaintEntry();
}

void Entry::SetEntry(char* source, unsigned char select)
{
    int count = 0;
    while (count < 255 && source[count]) ++count;
    char* text = const_cast<char*>(GetText());
    for (int i = 0; i < count; ++i) text[i] = source[i];
    text[count] = 0;
    length = count;
    if (select) {
        caret = count;
        anchor = 0;
    }
    repaintEntry();
    Paint();
}

int ListBox::chooseRow(int index)
{
    if (style & multipleSelection) return -1;
    int previous = currentSelection;
    if (index < -1 || index >= count) return previous;
    currentSelection = index;
    if (previous != index && (isInView(index) || isInView(previous)))
        UpdatePaint(previous, -1);
    return previous;
}
