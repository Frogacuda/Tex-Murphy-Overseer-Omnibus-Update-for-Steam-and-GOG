#pragma once
namespace panes {
// The script specifies travel in 10 ms units. Sample it on the monitor
// schedule, skipping obsolete positions after a slow present.
struct SlideClock {
    int length, edge, steps;
    bool closing;
    int extent(long long elapsed) const {
        long long travel = static_cast<long long>(length) * steps;
        long long distance = static_cast<long long>(length) * elapsed / 10000000;
        long long position = closing ? travel - distance : distance + static_cast<long long>(edge)*steps;
        return int(position / steps);
    }
    bool finished(int size) const { return closing ? size <= edge : size >= length; }
    long long duration() const {
        return length > edge && length > 0 ? (10000000LL * steps * (length-edge) + length-1) / length : 0;
    }
};
}
