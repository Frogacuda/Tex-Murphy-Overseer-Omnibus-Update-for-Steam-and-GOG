#pragma once

namespace puzzle
{
struct Cue {
    unsigned char *record;
    unsigned char *samples;

    template<class Bank> void release(Bank &bank)
    {
        if (samples) bank.free(samples);
        samples = nullptr;
        if (record) bank.destroy(record);
        record = nullptr;
    }

    template<class Bank> bool load(Bank &bank, char *archive, char *member)
    {
        release(bank);
        // On a failed read or allocation leave a reusable empty slot.
        if (bank.read(archive, member, &samples) != -1)
            record = bank.create(samples);
        if (record) return true;
        release(bank);
        return false;
    }
};
}
