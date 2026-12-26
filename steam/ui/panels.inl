#pragma pack(push, 1)
struct Status {
    unsigned char type;
    short value, x, y, flags;
    char reserved[8];
};

struct Settings {
    char reserved[0x84];
    int initial, value, mode, rate;
    int maxX, x, rangeX, drag;
    int maxY, y, rangeY, flags;
    char gap[36];
    int type;
    void Restore(Status*);
    void save(Status*);
    void awardScore();
};

void Settings::Restore(Status* saved)
{
    if (saved->type == type) {
        value = saved->value;
        x = saved->x;
        y = saved->y;
        flags = saved->flags;
    } else {
        *saved = {};
        value = initial;
        x = y = flags = 0;
    }
    rangeX = maxX > x ? maxX - x : 0;
    rangeY = maxY > y ? maxY - y : 0;
    drag = 0;
}

struct RateState {
    char reserved[0x84];
    int base, current, mode, rate;
    int low, high, busy, reservedA0;
    int altLow, altHigh, altBusy;
    char gap[0x1c];
    unsigned flags;
    void Refresh();
};

void RateState::Refresh()
{
    if (!(flags & 128) || mode != 1) return;
    if ((flags & 1) && busy) return;
    if ((flags & 2) && altBusy) return;
    // Keep the original 32-bit products and signed fractional shift.
    unsigned distance = flags & 2 ? unsigned(altHigh) - altLow : unsigned(high) - low;
    int fraction = int((rate & 0xffff) * distance) >> 16;
    int value = int(unsigned(base) - fraction - (rate >> 16) * distance);
    if (value >= 0) current = value;
}

struct GroupPanel {
    struct Marker {
        char reserved[0x2c];
        unsigned flags;
        bool visible() const { return !(flags & 8); }
    };
    struct Slot {
        Marker* marker;
        int id;
        unsigned char count, previous, changed;
    };
    char reserved[0x113];
    Slot slots[20];
    int gap, count;
    void Count();
};
#pragma pack(pop)

extern "C" void __stosd(unsigned long*, unsigned long, unsigned);
#pragma intrinsic(__stosd)

void GroupPanel::Count()
{
    unsigned long storage[64];
    __stosd(storage, 0, 64);
    auto* totals = reinterpret_cast<unsigned char*>(storage);
    for (int i = 0; i < count; ++i) {
        auto& slot = slots[i];
        if (slot.marker->visible()) {
            ++totals[slot.id];
            slot.previous = slot.count;
        }
    }
    for (int i = 0; i < count; ++i) {
        auto& slot = slots[i];
        if (slot.marker->visible()) slot.count = totals[slot.id];
    }
    // These two positions count as one when they are the only pair.
    if (slots[3].id == slots[10].id && slots[3].count == 2)
        slots[3].count = slots[10].count = 1;
    for (int i = 0; i < count; ++i) {
        auto& slot = slots[i];
        if ((slot.count > 1 && slot.previous == 1) ||
            (slot.count == 1 && slot.previous > 1))
            slot.changed = 1;
    }
}

#pragma pack(push, 1)
#include "../game/piece.h"
struct LargeStatusPanel {
    char reserved[0x119];
    unsigned count;
    char reserved11d[0x548 - 0x11d];
    PuzzlePiece pieces[50]; // Same capacity as InitializeBoardPieces.
    char beforeChain[0x10a0 - 0x548 - sizeof(pieces)];
    PuzzlePiece* head;
    int reserved10a4;
    Status* saved;
    struct Record { short x, y; unsigned char state, order; };
    static_assert(sizeof(Record) == 6);
    unsigned char* layout; // Packed count followed by one record per piece.
    unsigned char* state;
    char gap2[20];
    Settings* control;
    char gap3[5];
    unsigned first, second;
    char gap4[0x11fd - 0x10d9];
    unsigned char current;
    void restore();
    void save();
};

struct SmallStatusPanel {
    char reserved[0x1ad];
    Status* saved;
    unsigned char* state;
    unsigned char* payload;
    Settings* control;
    int gap2;
    unsigned first, second;
    char gap3[0x249 - 0x1c9];
    unsigned char current;
    void restore();
    void save();
};
#pragma pack(pop)

template<class Panel>
static __forceinline void restorePanel(Panel& panel)
{
    if (panel.control) {
        panel.control->Restore(panel.saved);
        panel.control->flags = int(panel.first + panel.second);
    }
    panel.current = *panel.state;
}

void LargeStatusPanel::restore() { restorePanel(*this); }
void SmallStatusPanel::restore() { restorePanel(*this); }

void Settings::save(Status* saved)
{
    saved->type = static_cast<unsigned char>(type);
    saved->value = static_cast<short>(value);
    saved->x = static_cast<short>(x);
    saved->y = static_cast<short>(y);
    saved->flags = static_cast<short>(flags);
}

void SmallStatusPanel::save()
{
    if (control) control->save(saved);
    *state = current;
}

// The puzzle records share a header but use different packed save formats.
#pragma pack(push, 1)
struct ThreeDialPanel : SmallStatusPanel {
    char gapToDials[0x4f7 - sizeof(SmallStatusPanel)];
    struct Dial { int position; char reserved[0x54]; } dials[3];
    void reset();
    void saveDials();
};

void ThreeDialPanel::reset()
{
    restore();
    // Each lever moves an even number of teeth (32, 18 or 34).
    // A partial turn or an invalid position cannot reach the solution.
    const int teeth[] = {32,18,34};
    bool resume = payload[0] == 1 && (payload[1] || payload[2] || payload[3]);
    for (int i = 0; i < 3; ++i)
        if (payload[i+1] >= teeth[i] || (payload[i+1] & 1)) resume = false;
    if (resume) {
        for (int i = 0; i < 3; ++i) dials[i].position = payload[i+1];
        return;
    }
    dials[0].position = 22;
    dials[1].position = 14;
    dials[2].position = 22;
    payload[0] = 1;
}

void ThreeDialPanel::saveDials()
{
    save();
    for (int i = 0; i < 3; ++i)
        payload[1 + i] = static_cast<unsigned char>(dials[i].position);
}

struct SelectorPanel : SmallStatusPanel {
    char gapToSlots[0x4db - sizeof(SmallStatusPanel)];
    struct Slot { char reserved[0x1c]; int value; } slots[3];
    char gapToSelection;
    int selection;
    void loadSelection();
    void saveSelection();
};

void SelectorPanel::loadSelection()
{
    restore();
    auto* data = reinterpret_cast<int*>(payload);
    selection = *data++;
    for (auto& slot : slots) slot.value = *data++;
}

void SelectorPanel::saveSelection()
{
    save();
    auto* data = reinterpret_cast<int*>(payload);
    *data++ = selection;
    for (auto& slot : slots) *data++ = slot.value;
}

struct BoardPanel : SmallStatusPanel {
    char gapToBoard[0x577 - sizeof(SmallStatusPanel)];
    unsigned char board[130];
    unsigned char currentIndex;
    char gapToIndex[7];
    int restoredIndex;
    void loadBoard();
    void saveBoard();
};

void BoardPanel::loadBoard()
{
    restore();
    restoredIndex = payload[1] < 5 ? int(payload[1]) : -1;
    memcpy(board, payload + 4, sizeof(board));
}

void BoardPanel::saveBoard()
{
    save();
    payload[0] = sizeof(board);
    payload[1] = currentIndex;
    memcpy(payload + 4, board, sizeof(board));
}

struct SixBytePanel : SmallStatusPanel {
    char gapToPieces[0x4db - sizeof(SmallStatusPanel)];
    unsigned char pieces[6];
    void loadPieces();
    void savePieces();
};

void SixBytePanel::loadPieces()
{
    restore();
    memcpy(pieces, payload, sizeof(pieces));
}

void SixBytePanel::savePieces()
{
    save();
    memcpy(payload, pieces, sizeof(pieces));
}

struct JigsawPanel : SmallStatusPanel {
    char gapToPieces[0x549 - sizeof(SmallStatusPanel)];
    unsigned char pieces[106];
    void loadPieces();
    void savePieces();
};

void JigsawPanel::loadPieces()
{
    restore();
    memcpy(pieces, payload, sizeof(pieces));
}

void JigsawPanel::savePieces()
{
    save();
    memcpy(payload, pieces, sizeof(pieces));
}
#pragma pack(pop)

void LargeStatusPanel::save()
{
    if (control) control->save(saved);
    // Store pieces in array order with a separate drawing order from the list.
    unsigned char order = 0;
    for (auto piece = head; piece; piece = piece->next) piece->order = order++;
    const auto savedCount = static_cast<unsigned short>(count);
    memcpy(layout, &savedCount, sizeof savedCount);
    for (unsigned i = 0; i < count; ++i) {
        const auto& piece = pieces[i];
        const Record dst{short(piece.bounds.left), short(piece.bounds.top), piece.orientation, piece.order};
        memcpy(layout + sizeof savedCount + i * sizeof dst, &dst, sizeof dst);
    }
    *state = current;
}
