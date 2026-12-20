// Several controls have identical handlers. Keep the original virtual
// slots in the player, sharing the implementation of each behavior.
void Window::forwardChar(int key) { parent->OnChar(key); }
void Window::forwardKey(int key) { parent->OnKeyDown(key); }
void Window::forwardPress(int x, int y) { parent->OnLBDown(x, y); }
void Window::forwardRelease(int x, int y) { parent->OnLBUp(x, y); }
void Window::forwardMotion(int x, int y) { parent->OnMouseMove(x, y); }

void Window::forwardOptionalKey(int key)
{
    if (parent) parent->OnKeyDown(key);
}

void Window::helpKey(int key)
{
    if (key == 0x70) OnHelp(); // F1
    else if (parent) parent->OnKeyDown(key);
}

void Window::buttonKey(int key)
{
    if (key == ' ' || key == 13) parent->OnCommand(this, buttonClick);
    else parent->OnKeyDown(key);
}

void Window::activateButton() { parent->OnCommand(this, buttonClick); }

void Window::activateRadio()
{
    OnLBDown(bounds.left, bounds.top);
    OnLBUp(bounds.left, bounds.top);
}

void Window::OnSysKeyDown(int key)
{
    altDown = 1;
    OnKeyDown(key);
    altDown = 0;
}

void Window::OnHelp() { if (parent) parent->OnHelp(); }
void Window::OnShiftChanged(int shift) { if (parent) parent->OnShiftChanged(shift); }

void Window::OnCommand(Window* control, int)
{
    switch (control->GetID()) {
        case 1: OnOK(); break;
        case 2: OnCancel(); break;
        case 9: OnHelp(); break;
    }
}

void Window::paintOnFocus() { Paint(); }
void Window::paintOnBlur(int) { Paint(); }
void Window::paintScrollFocus() { if (!(style & 8)) Paint(); }
void Window::paintOnRefresh(int redraw) { if (redraw) Paint(); }

struct ChoiceFocus : Window {
    char gap[12];
    int mode;
    void refresh(int redraw);
};

void ChoiceFocus::refresh(int redraw)
{
    if (redraw && (mode == 5 || mode == 6)) Paint();
}

struct CountdownControl : Window {
    int remaining;
    unsigned char flags;
    char gap[7];
    Window* receiver;
    void tick(int);
};

void CountdownControl::tick(int)
{
    if ((flags & 3) == 1 && remaining) {
        --remaining;
        receiver->OnCommand(this, 0);
    }
}

void Window::setFirstDefault(int value)
{
    for (Window* child = firstChild; child; child = child->nextSibling) {
        if (child->style & 0x100) {
            child->SetDefault(value);
            break;
        }
    }
}

void Dialog::SetEnterKeyToDefault() { setFirstDefault(1); }
void Dialog::ClearEnterKeyDefault() { setFirstDefault(0); }

void Window::showFamily(bool showChildren)
{
    style &= ~2UL;
    Show();
    for (Window* child = firstChild; child; child = child->nextSibling) {
        child->style &= ~2UL;
        if (showChildren) child->Show();
    }
}

void Window::ShowHidden()
{
    if (style & 2) showFamily(true);
}

// The drop-down clears its children's hidden flags without opening the list.
void ComboBox::ShowHidden() { showFamily(false); }

struct odstruct {
    Window* owner;
    char reserved[20];
    int type, id;
};

void ComboBox::OnOwnerDraw(odstruct* event)
{
    event->id = GetID();
    event->type = 0x85;
    event->owner = this;
    Parent()->OnOwnerDraw(event);
}

void Entry::HideCursor()
{
    Paint();
    cursorVisible = 0;
}

void Entry::GetEntry(char* out, int capacity)
{
    if (!out || capacity <= 0) return;
    const char* source = GetText();
    int length = 0;
    while (length + 1 < capacity && source[length]) {
        out[length] = source[length];
        ++length;
    }
    out[length] = 0;
}

struct ProgressDisplayWindow : Window { void Dismiss(); };
void ProgressDisplayWindow::Dismiss() { Hide(1); }
void TextListView::show() { list->Show(); }

void ListBox::SetNoScroll()
{
    scrollBar->MakeHidden();
    hideScrollBar = 1;
}

#pragma pack(push, 1)
struct RadioSelection : Dialog {
    char reserved[0x20];
    int selected;
    void choose(Window* sender, int);
};
#pragma pack(pop)

void RadioSelection::choose(Window* sender, int)
{
    if (sender->GetID() == 2) {
        EndDialog(0);
        selected = -1;
    } else if (sender->GetID() == 1) {
        EndDialog(1);
        auto radio = static_cast<Radio*>(GetDlgItem(2401));
        selected = static_cast<unsigned char>(radio->GetState()) ? 0 : 1;
    }
}

void Window::OnSetText() { if (IsVisible()) Paint(); }
void Window::OnEnable() { if (IsVisible()) Paint(); }
void Window::OnDisable() { if (IsVisible()) Paint(); }

void Window::MakeHidden()
{
    if (IsVisible()) Hide(1);
    style |= 2;
    for (auto* child = firstChild; child; child = child->nextSibling)
        child->style |= 2;
}

void Dialog::OnKeyDown(int key)
{
    if (key == 0x70) {
        if (auto* help = GetDlgItem(9)) OnCommand(help, buttonClick);
    }
}

void Dialog::Move(int x, int y) { Window::Move(x, y); }
void Dialog::runModal() { DoModal(); }
int MsgBox::DoMessage() { return DoModal(); }

void Entry::OnLBUp(int, int)
{
    if (captured) {
        ReleaseFocus();
        captured = 0;
    }
}

void Button::Paint() { Draw(1); }
void Button::SetDefault(int value)
{
    if (defaultButton == value) return;
    defaultButton = value;
    if (!(drawFlags & 16)) Draw(1);
}

void Radio::Paint() { Draw(); }
void Radio::SetState(int value)
{
    if (state == value) return;
    state = value;
    Draw();
}

void Checkbox::Paint() { Draw(); }
void Checkbox::SetValue(char value) { SetCheck(static_cast<unsigned char>(value)); }
void Checkbox::SetCheck(int value)
{
    if (checked == value) return;
    checked = value != 0;
    Draw();
}

void ComboBox::OnSetFocus() { if (IsVisible()) DrawSelection(nullptr); }
void ComboBox::OnLooseFocus(int) { if (IsVisible()) DrawSelection(nullptr); }

int ComboBox::SetCurSel(int index)
{
    int result = list->SetCurSel(index);
    Paint();
    return result;
}
int ComboBox::AddItem(char* text, int value) { return list->AddItem(text, value); }
void ComboBox::RemoveItem(int index)
{
    list->RemoveItem(index);
    Paint();
}
void CaptionWindowState::Erase() { if (window) window->Reset(1); }
void TextListView::clear() { if (list) list->Reset(1); }

void PuzzleDialog::runSmall()
{
    DoModal();
    finishSmall();
}

void PuzzleDialog::runLarge()
{
    DoModal();
    finishLarge();
}

void PuzzleDialog::runScoredSmall()
{
    DoModal();
    awardSmall();
    finishSmall();
}

void PuzzleDialog::runScoredLarge()
{
    DoModal();
    awardLarge();
    finishLarge();
}
