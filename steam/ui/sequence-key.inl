// An incorrect key can itself begin another attempt.
static __forceinline bool completeSequence(unsigned key, const unsigned char* sequence, unsigned& index)
{
    if (scoreMode == 1) return false;
    if (sequence[index] == key) ++index;
    else index = sequence[0] == key ? 1 : 0;
    if (sequence[index]) return false;
    scriptBytes[0] = 3;
    return true;
}

#pragma pack(push, 1)
struct TimedSequence {
    char dialog[0x109];
    unsigned index;
    const unsigned char* sequence;
    char state[0x1c1 - 0x111];
    unsigned first, second;
    void enter(unsigned key);
};

struct ChoiceSequence {
    char dialog[0x1fb];
    unsigned index;
    const unsigned char* sequence;
    void enter(unsigned key);
};

struct BoardSequence {
    char dialog[0x130];
    const unsigned char* sequence;
    unsigned index;
    char state[0x10d1 - 0x138];
    unsigned first, second;
    void enter(unsigned key);
};
#pragma pack(pop)

void TimedSequence::enter(unsigned key)
{
    if (completeSequence(key, sequence, index)) {
        first = second = 0;
        reinterpret_cast<Dialog*>(this)->EndDialog(0);
    }
}

void ChoiceSequence::enter(unsigned key)
{
    if (completeSequence(key, sequence, index))
        reinterpret_cast<Dialog*>(this)->EndDialog(0);
}

void BoardSequence::enter(unsigned key)
{
    if (completeSequence(key, sequence, index)) {
        first = second = 0;
        reinterpret_cast<Dialog*>(this)->EndDialog(0);
    }
}
