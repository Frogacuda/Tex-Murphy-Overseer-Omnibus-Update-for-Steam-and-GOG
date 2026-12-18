#pragma once

namespace scenePlayback
{
struct SequenceClock {
    int interval, remaining;

    bool tick(unsigned elapsed)
    {
        if (interval <= 0) return false;
        // Keep the phase across long frames. The stream receives one update
        // per presentation even when several deadlines have passed.
        long long left = static_cast<long long>(remaining) - elapsed;
        if (left > 0) {
            remaining = static_cast<int>(left);
            return false;
        }
        remaining = interval - static_cast<int>((-left) % interval);
        return true;
    }
};
}
