// Script operands index the game's shared byte and word banks. The engine
// reads the destination operand first, even when both operands are words.
extern "C" {
    extern unsigned char scriptBytes[];
    extern unsigned short scriptWords[];
    extern unsigned short gameScore, balance, sceneNumber;
    extern unsigned char scriptMode, firstOption;
    extern ScriptOptionStore* scriptOptions;
    int gameRandom();
}

void Settings::awardScore()
{
    gameScore += static_cast<unsigned short>(value);
    itemStateChanged = 1;
}

void ScriptOptionStore::SetFirst(int value)
{
    firstOption = static_cast<unsigned char>(value);
}

void ScriptMachine::addBalance()
{
    balance += ReadSignedWord();
    itemStateChanged = 1;
}

void ScriptMachine::addScore()
{
    gameScore += static_cast<signed char>(*cursor++);
    itemStateChanged = 1;
}

void ScriptMachine::addByte()
{
    int index = ReadWord();
    scriptBytes[index] += *cursor++;
}

void ScriptMachine::branchByteEqual()
{
    int index = ReadWord();
    branchIf(scriptBytes[index] == *cursor++);
}

void ScriptMachine::branchWordEqual()
{
    int index = ReadWord();
    branchIf(scriptWords[index] == ReadWord());
}

void ScriptMachine::branchByteDifferent()
{
    int index = ReadWord();
    branchIf(scriptBytes[index] != *cursor++);
}

void ScriptMachine::branchByteGreater()
{
    int index = ReadWord();
    branchIf(scriptBytes[index] > *cursor++);
}

void ScriptMachine::branchByteLess()
{
    int index = ReadWord();
    branchIf(scriptBytes[index] < *cursor++);
}

void ScriptMachine::setByteBits()
{
    int index = ReadWord();
    scriptBytes[index] |= *cursor++;
}

void ScriptMachine::randomByte()
{
    unsigned start = ReadWord();
    unsigned end = ReadWord();
    int destination = ReadWord();
    auto span = static_cast<unsigned short>(end - start);
    // Equal endpoints specify a constant. Still consume all three words.
    if (span) start += gameRandom() % span;
    scriptBytes[destination] = static_cast<unsigned char>(start);
}

void ScriptMachine::Opcode28()
{
    sceneNumber = *cursor++;
}

void ScriptMachine::Opcode8B()
{
    scriptMode = *cursor++;
}

void ScriptMachine::Opcode0C()
{
    int index = ReadWord();
    scriptBytes[index] = *cursor++;
}

void ScriptMachine::Opcode3D()
{
    int index = ReadWord();
    scriptWords[index] = ReadWord();
}

void ScriptMachine::Opcode82()
{
    int destination = ReadWord();
    scriptBytes[destination] = scriptBytes[ReadWord()];
}

void ScriptMachine::OpcodeA0()
{
    scriptOptions->SetFirst(*cursor++);
}

void ScriptMachine::OpcodeA1()
{
    scriptOptions->SetSecond(*cursor++);
}

void ScriptMachine::subtractBalance()
{
    balance -= ReadSignedWord();
    itemStateChanged = 1;
}

void ScriptMachine::clearBalance()
{
    balance = 0;
    itemStateChanged = 1;
}

int ScriptOptionStore::takeOption()
{
    if (option) {
        int value = option;
        option = 0;
        return value;
    }
    return firstOption ? firstOption : 100;
}

#pragma pack(push, 1)
struct PendingChoice {
    unsigned char complete, prefix[10];
    unsigned value;
    unsigned char reserved[0x20 - 15], pending;
    int accept();
};
#pragma pack(pop)

int PendingChoice::accept()
{
    if (!pending) return 0;
    pending = 0;
    scriptWords[0] = static_cast<unsigned short>(value);
    scriptOptions->restorePosition();
    complete = 1;
    return 1;
}
