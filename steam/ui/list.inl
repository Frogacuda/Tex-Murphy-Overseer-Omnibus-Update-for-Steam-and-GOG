constexpr unsigned multipleSelection = 0x40000000;
constexpr unsigned noSelection = 0x4000;
constexpr unsigned selected = 1;

void ListBox::SetMultiSel() { style |= multipleSelection; }
void ListBox::SetNoSel() { style |= noSelection; }
int ListBox::GetCount() { return count; }

int ListBox::GetCurSel()
{
    return (style & multipleSelection) ? -1 : currentSelection;
}

// Rows are variable length. Sorting changes the index, leaving row storage in place.
// Callers use nonnegative indices. Preserve the original upper-bound check.
lbstruct* ListBox::GetItem(int index)
{
    if (count <= 0 || index >= count)
        return nullptr;
    return reinterpret_cast<lbstruct*>(items + offsets[index]);
}

int ListBox::GetItemData(int index)
{
    auto row = GetItem(index);
    return row ? row->data : 0;
}

int ListBox::SetItemData(int index, int data)
{
    auto row = GetItem(index);
    if (!row)
        return -1;
    int previous = row->data;
    row->data = data;
    return previous;
}

int ListBox::IsItemSelected(int index)
{
    auto row = GetItem(index);
    return row && (row->flags & selected);
}

int ListBox::FindItem(int data)
{
    for (int index = 0; index < count; ++index)
        if (GetItem(index)->data == data)
            return index;
    return -1;
}

int ComboBox::GetCurSel() { return list->GetCurSel(); }
int ComboBox::GetCount() { return list->GetCount(); }

class TextListView {
    ListBox* list;
    int position;
public:
    TextListView(ListBox*);
    void hook44B0EA();
    int data(int);
    int selection();
    int itemText(int, char*);
    void show();
    void clear();
};

int TextListView::data(int index) { return list->GetItemData(index); }
int TextListView::selection() { return list->GetCurSel(); }

int ListBox::FindItem(char* label)
{
    for (int i = 0; i < count; ++i) {
        const char* row = GetItem(i)->text;
        const char* key = label;
        while (*row && *row == *key) {
            ++row;
            ++key;
        }
        if (*row == *key) return i;
    }
    return -1;
}

int ListBox::GetItem(int index, char* destination)
{
    if (index < 0) return 0;
    auto row = GetItem(index);
    if (!row) return 0;
    int length = 0;
    while ((destination[length] = row->text[length]) != 0) ++length;
    return length;
}

int ListBox::GetItem(int index, char* destination, int capacity)
{
    auto row = GetItem(index);
    if (!row) return 0;
    unsigned length = 0;
    while (row->text[length]) ++length;
    if (length < static_cast<unsigned>(capacity)) {
        for (unsigned i = 0; i <= length; ++i) destination[i] = row->text[i];
    } else {
        // Original truncation reserves two bytes and only writes the final one.
        for (int i = 0; i < capacity - 2; ++i) destination[i] = row->text[i];
        destination[capacity - 1] = 0;
    }
    int copied = 0;
    while (destination[copied]) ++copied;
    return copied;
}

int TextListView::itemText(int index, char* out) { return list->GetItem(index, out); }

int ComboBox::FindItem(char* label) { return list->FindItem(label); }
int ComboBox::GetItem(int index, char* out) { return list->GetItem(index, out); }

void ListBox::OnLBDblClick(int, int)
{
    if (currentSelection >= 0) Parent()->OnCommand(this, 502);
}

struct CaptionWindowState {
    ListBox* window;
    int ownsWindow;
    CaptionWindowState(ListBox*);
    void Erase();
};

CaptionWindowState::CaptionWindowState(ListBox* target)
    : window(target), ownsWindow(0)
{
    if (window) window->SetNoSel();
}

TextListView::TextListView(ListBox* target) : list(target), position(0)
{
    list->style |= 0x4000;
    list->SetNoCopyScroll();
}
void TextListView::hook44B0EA() {}

int ComboBox::FindItem(int data) { return list->FindItem(data); }
int ComboBox::SetItemData(int index, int data) { return list->SetItemData(index, data); }
int ComboBox::GetItemData(int index) { return list->GetItemData(index); }

int ComboBox::Reset()
{
    list->Reset(1);
    Paint();
    return 0;
}
