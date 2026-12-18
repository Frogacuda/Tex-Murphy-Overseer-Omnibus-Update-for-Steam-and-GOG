#include "script.h"

static_assert(sizeof(ScriptMachine) == 0x98d);

unsigned char* ScriptMachine::ReadAddress()
{
    unsigned char* address = program + operand();
    cursor += 2;
    return address;
}

short ScriptMachine::ReadSignedWord()
{
    const short value = static_cast<short>(operand());
    cursor += 2;
    return value;
}

unsigned short ScriptMachine::ReadWord()
{
    const unsigned short value = operand();
    cursor += 2;
    return value;
}

void ScriptMachine::Opcode00() { stopped = 1; }
void ScriptMachine::Opcode03() { branchIf(action == Look); }
void ScriptMachine::Opcode04() { branchIf(predicate != 0); }
void ScriptMachine::Opcode05() { branchIf(action == Get); }
void ScriptMachine::Opcode06() { branchIf(action == Move); }
void ScriptMachine::Opcode07() { branchIf(action == Inventory); }
void ScriptMachine::Opcode08() { branchIf(action == Talk); }
void ScriptMachine::Opcode09() { branchIf(action == Open); }
void ScriptMachine::Opcode0E() { jump(); }
void ScriptMachine::Opcode12() { branchIf(action == Off); }
void ScriptMachine::Opcode19() { if (queryingActions) stopped = 1; }
void ScriptMachine::Opcode21() { branchIf(action == On); }
void ScriptMachine::Opcode36() { availableActions = ReadWord(); }
void ScriptMachine::Opcode38() { branchIf(*cursor++ == selector); }
void ScriptMachine::Opcode39() { cursor = savedCursor; }
void ScriptMachine::Opcode41() { savedCursor = cursor + 2; jump(); }
void ScriptMachine::Opcode43() { branchIf(action == Close); }
void ScriptMachine::Opcode7F() { scriptOption = *cursor++; }
void ScriptMachine::Opcode8A() { option98C = 0; }
void ScriptMachine::OpcodeA3()
{
    coordinateX = ReadSignedWord();
    coordinateY = ReadSignedWord();
}

// Reserved instructions still have a width. Advancing by the encoded operand
// size keeps the next dispatch aligned even when the operation has no effect.
void ScriptMachine::Opcode46() { cursor += 1; }
void ScriptMachine::Opcode51() { cursor += 1; }
void ScriptMachine::Opcode83() { cursor += 1; }
void ScriptMachine::Opcode91() { cursor += 1; }
void ScriptMachine::Opcode01() { cursor += 2; }
void ScriptMachine::Opcode0A() { cursor += 2; }
void ScriptMachine::Opcode33() { cursor += 2; }
void ScriptMachine::Opcode3B() { cursor += 2; }
void ScriptMachine::Opcode63() { cursor += 2; }
void ScriptMachine::Opcode6D() { cursor += 2; }
void ScriptMachine::Opcode73() { cursor += 2; }
void ScriptMachine::Opcode74() { cursor += 2; }
void ScriptMachine::Opcode89() { cursor += 2; }
void ScriptMachine::Opcode8E() { cursor += 2; }
void ScriptMachine::Opcode50() { cursor += 3; }
void ScriptMachine::Opcode6E() { cursor += 4; }
void ScriptMachine::Opcode4F() { cursor += 10; }
void ScriptMachine::Opcode1C() {}
void ScriptMachine::Opcode2A() {}
void ScriptMachine::Opcode2C() {}
void ScriptMachine::Opcode52() {}
void ScriptMachine::Opcode5B() {}
void ScriptMachine::Opcode6B() {}
void ScriptMachine::Opcode6C() {}
void ScriptMachine::OpcodeA8() {}

class ScriptOptionStore {
    unsigned char prefix[0x14];
    unsigned current, reserved18, resume;
    unsigned char reserved[0x991 - 0x20], option;
public:
    __forceinline bool hasCursor() const { return current != 0; }
    __forceinline unsigned char& stopFlag() { return prefix[1]; }
    __forceinline void restorePosition() { current = resume; }
    int takeOption();
    void SetSecond(int value);
    void SetFirst(int value);
};

void ScriptOptionStore::SetSecond(int value)
{
    option = static_cast<unsigned char>(value);
}

struct SceneVector { float x, y, z; };

class OpcodeObjectSet {
    struct Slot {
        unsigned char reserved[0x40a4];
        int state;
    };
    struct Device {
        int (__stdcall **controls)(Device*);
    };
    unsigned char reserved[8];
    Device* device;
    Slot* slots[11];
    unsigned char reserved38[0xf4 - 0x38];
    int active;
public:
    void PlaceListener(const SceneVector*, const SceneVector*, const SceneVector*);
    int Control8();
    int Control9();
    int FindFreeSlot();
    int GetState(int index);
};

int OpcodeObjectSet::GetState(int index)
{
    if (index < 0 || index > 10 || !active) return 3;
    return slots[index]->state;
}

// Index 10 is the special slot and is excluded from normal allocation.
int OpcodeObjectSet::FindFreeSlot()
{
    for (int i = 0; i < 10; ++i)
        if (slots[i] && slots[i]->state == 3) return i;
    return -1;
}

// This opcode consumes the selector even though both outcomes take the jump.
void ScriptMachine::skipSelectorAndJump()
{
    ++cursor;
    jump();
}

void ScriptMachine::branchWhilePlaying()
{
    branchIf(!SongFinished());
}

void ScriptMachine::Opcode30()
{
    selectAction(3);
}

void ScriptMachine::Opcode31()
{
    selectAction(4);
}

void ScriptMachine::Opcode32()
{
    selectAction(5);
}

void ScriptMachine::loadMusic()
{
    song = static_cast<short>(ReadWord());
    LoadSongNumber(song);
}

void ScriptMachine::Opcode57()
{
    PauseSong();
}

void ScriptMachine::Opcode56()
{
    StartSong();
}

void ScriptMachine::Opcode58()
{
    ResumeSong();
}

void ScriptMachine::Opcode47()
{
    runSceneService();
    stopped = 1;
}

void ScriptMachine::Opcode4C()
{
    playScriptCue(ReadWord());
}

void ScriptMachine::Opcode59()
{
    ReleaseSong();
}

void ScriptMachine::Opcode35()
{
    scheduleScriptEvent(ReadWord() * 100, 3);
}

int OpcodeObjectSet::Control8()
{
    return active && device->controls[8](device) == 0;
}

int OpcodeObjectSet::Control9()
{
    return active && device->controls[9](device) == 0;
}
