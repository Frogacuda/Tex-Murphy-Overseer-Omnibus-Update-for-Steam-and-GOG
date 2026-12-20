#include "script-services.h"
#include "travel-list.h"

void ScriptMachine::Opcode67() { playerServices.setHeight(ReadSignedWord()); }
void ScriptMachine::Opcode86() { playerServices.saveProfile(); }

void ScriptMachine::branchAboveHeight()
{
    short height = sceneHeight;
    branchIf(height > ReadSignedWord());
}

void ScriptMachine::limitHeight()
{
    short limit = ReadSignedWord();
    playerServices.setCeiling(limit);
    if (sceneHeight > limit) playerServices.setHeight(limit);
}

void ScriptMachine::raiseHeight()
{
    short limit = ReadSignedWord();
    playerServices.setFloor(limit);
    if (sceneHeight < limit) playerServices.setHeight(limit);
}

void ScriptMachine::branchMaskedFlags()
{
    unsigned flags = stateFlags[ReadWord()] & 0xfb;
    branchIf(*cursor++ == flags);
}

void ScriptMachine::branchFlagSet()
{
    branchIf(stateFlags[ReadSignedWord()] != 0);
}

void ScriptMachine::branchCodeEqual()
{
    unsigned value = stateCodes[*cursor++];
    branchIf(value == ReadWord());
}

void ScriptMachine::checkpoint()
{
    cursor += 6;
    playerServices.checkpoint();
    savedCursor = cursor - 1;
    active = 0;
}

void ScriptMachine::Opcode1D()
{
    int item = *cursor++;
    playerServices.changeItem(item, *cursor++);
}

void ScriptMachine::Opcode5E()
{
    int item = *cursor++;
    playerServices.changeSecondary(item, *cursor++);
}


extern "C" {
    extern ItemState inventoryPlayer;
    extern unsigned char itemLookup[], itemProperties[];
}

// The 128 saved flags include reserved space. The destination map ends
// after 64 bytes, immediately before the panel rectangles.
static bool listedDestination(int id)
{
    int place = travelList::place(itemLookup, id);
    return place >= 0 && !(itemProperties[9 * place] & 1);
}

int ItemPanelService::available(int id)
{
    return listedDestination(id);
}

void ItemState::changeScene(int id, int value)
{
    unsigned char action = static_cast<unsigned char>(value);
    if (unsigned(id) >= travelList::flags) return;
    if (!listedDestination(id)) {
        current[id] = action == 8 ? 0 : action;
        itemStateChanged = 1;
        return;
    }
    auto* list = reinterpret_cast<ItemList*>(current + 128);
    const int before = list->count;
    ChangeItem(id, action, current, list);
    auto ids = list->entries();
    // This list reserves its first position for item one.
    if (before > 0 && list->count > before && ids[1] == 1) {
        ids[1] = ids[0];
        ids[0] = 1;
    }
}

void ScriptMachine::Opcode9F()
{
    inventoryPlayer.restore();
    if (itemPanel) itemPanel->resetSelection();
}

void ScriptMachine::stashItems()
{
    inventoryPlayer.save();
    // Locked destinations may survive individual removals. Empty the
    // visible list explicitly, preserving the backup and page header.
    for (int i = 0; i < travelList::flags; ++i) inventoryPlayer.changeScene(i, 0);
    reinterpret_cast<ItemList*>(inventoryPlayer.current + travelList::flags)->count = 0;
    if (itemPanel) itemPanel->resetSelection();
}

void ScriptMachine::updateChapter()
{
    int first = *cursor++;
    int second = *cursor++;
    chapterService->update(first, second, *cursor++);
}

struct InventoryFilter {
    void Apply(ItemList*);
    void compact(int offset);
};

void InventoryFilter::Apply(ItemList* list)
{
    short count = list->count;
    if (unsigned(count) > travelList::flags) return;
    auto entries = reinterpret_cast<short*>(list->entries());
    auto out = entries;
    for (int i = 0; i < count; ++i) {
        *out = entries[i];
        int place = travelList::place(itemLookup, entries[i]);
        if (place < 0 || itemProperties[9 * place]) --list->count;
        else ++out;
    }
}

void InventoryFilter::compact(int offset)
{
    auto& list = *reinterpret_cast<ItemList*>(inventoryPlayer.firstList);
    int start = *reinterpret_cast<short*>(list.header) + offset;
    int out = start;
    int count = list.count;
    for (int i = start; i < count; ++i) {
        unsigned short id = list.entries()[i];
        if (id == 0xffff) --list.count;
        else list.entries()[out++] = id;
    }
}
