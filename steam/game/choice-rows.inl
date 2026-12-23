#pragma pack(push, 1)
struct AnswerRows {
    char prefix[0x4db];
    unsigned char alternate[26], answers[5][26], entries[5][26];
    unsigned matches();
};
struct ChoicePanel {
    RowFocus focus;
    int editing;
    void Hover(int, int);
};
struct PictureSlots {
    char prefix[0x119];
    unsigned first[4], second[4];
    LinkedPicture* pictures[4];
    void clear();
};
#pragma pack(pop)
static_assert(sizeof(RowFocus) == 0x5fd);

unsigned AnswerRows::matches()
{
    for (unsigned row=0; row<5; ++row) {
        unsigned char text[27];
        unsigned used = 0;
        for (unsigned char c : entries[row]) {
            if (!c) break;
            if (c == ' ' && (!used || text[used-1] == ' ')) continue;
            text[used++] = c;
        }
        if (used && text[used-1] == ' ') --used;
        text[used] = 0;
        if (compareFolded(text, answers[row]) &&
            (row != 4 || compareFolded(text, alternate))) {
            auto typed = reinterpret_cast<const char *>(text);
            if (!translation::answer(640+row,nullptr,typed) &&
                (row!=4 || !translation::answer(645,nullptr,typed))) return 0;
        }
    }
    return 1;
}

void ChoicePanel::Hover(int x, int y)
{
    if (editing >= 0) return;
    auto* dialog = reinterpret_cast<Dialog*>(this);
    for (int row = 0; row < 5; ++row) {
        auto rect = dialog->GetDlgItem(2700 + row)->WindowRect();
        if (x >= rect.left && x <= rect.right && y >= rect.top && y <= rect.bottom) {
            focus.select(row);
            return;
        }
    }
    if (focus.current >= 0) focus.select(-1);
}

void ListBox::Sort()
{
    // Sort the offsets only. Halve the gap, rounding up, and repeat the
    // adjacent pass until it completes without exchanging any rows.
    for (int gap = (count + 1) / 2; gap; gap = (gap + 1) / 2) {
        bool exchanged = false;
        for (int i = 0; i + gap < count; ++i) {
            auto* key = reinterpret_cast<unsigned char*>(items) + 8 + sortIndex;
            auto* a = key + offsets[i];
            auto* b = key + offsets[i + gap];
            int order = caseSort ? comparePrefix(a, b, sortLength) : compareFoldedPrefix(a, b, sortLength);
            if (sortDirection ? order < 0 : order > 0) {
                int temp = offsets[i];
                offsets[i] = offsets[i + gap];
                offsets[i + gap] = temp;
                exchanged = true;
            }
        }
        if (gap == 1 && !exchanged) break;
    }
}

struct SelectionPanel {
    void* owner;
    struct Entry { SelectionItem item; int padding[2]; } entries[6];
    SelectionPanel(void*);
};
static_assert(sizeof(SelectionPanel::Entry) == 44);
SelectionPanel::SelectionPanel(void* parent)
{
    owner = parent;
    const int ids[] = {2031, 2025, 2026, 2029, 2030, 2024};
    for (int i=0; i<6; ++i)
        entries[i].item.resourceId = ids[i];
    ClearSceneWorkspace();
}

void PictureSlots::clear()
{
    for (int i=0; i<4; ++i) {
        if (auto* picture = pictures[i]) {
            picture->release();
            freeGameObject(picture);
        }
        pictures[i] = nullptr;
        first[i] = second[i] = 0;
    }
}

PairGroup::PairGroup(const PairGroup* source)
{
    *this = *source;
    reinterpret_cast<Quad*>(this)->rebuild();
}
