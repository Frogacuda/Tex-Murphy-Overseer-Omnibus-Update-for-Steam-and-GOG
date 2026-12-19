#include <cassert>
#include "../render/puzzles/puzzle-cue.h"

struct Bank {
    unsigned char record{}, samples{};
    bool reading = true, allocating = true, hasRecord = false, hasSamples = false;
    int read(char *, char *, unsigned char **out)
    {
        assert(!hasRecord && !hasSamples);
        if (!reading) return -1;
        hasSamples = true;
        *out = &samples;
        return 1;
    }
    unsigned char *create(unsigned char *p)
    {
        assert(p == &samples && hasSamples && !hasRecord);
        hasRecord = allocating;
        return allocating ? &record : nullptr;
    }
    void free(unsigned char *p)
    {
        assert(p == &samples && hasSamples);
        hasSamples = false;
    }
    void destroy(unsigned char *p)
    {
        assert(p == &record && hasRecord && !hasSamples);
        hasRecord = false;
    }
};
int main()
{
    for (unsigned sequence = 0; sequence < 4096; ++sequence)
    {
        Bank bank;
        puzzle::Cue cue{};
        for (int step = 0; step < 6; ++step)
        {
            unsigned op = (sequence >> (2*step)) & 3;
            if (!op) cue.release(bank);
            else
            {
                bank.reading = op != 1;
                bank.allocating = op != 2;
                bool loaded = cue.load(bank, nullptr, nullptr);
                assert(loaded == (op == 3));
            }
            assert(bool(cue.record) == bank.hasRecord && bool(cue.samples) == bank.hasSamples);
        }
        cue.release(bank);
        assert(!bank.hasRecord && !bank.hasSamples);
    }
}
