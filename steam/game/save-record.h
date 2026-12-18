#pragma once

namespace savedProfiles {
// A header-only query may receive the live profile. Only the staged full
// read owns inventory that can be converted from version zero.
template<class Read, class Filter>
int loadRecord(unsigned char *state, unsigned char *header, bool full, bool migrate,
               Read read, Filter filter)
{
    if (read(header, 0x100) != 0x100) return -1;
    if (*header > 1) {
        state[0x200a] = 1;
        return -1;
    }
    if (full && read(state+0x100, 0x1f00) != 0x1f00) return -1;
    if (!*header && migrate) {
        if (full) {
            auto valid = [](const unsigned char *list) {
                // Each 394-byte inventory holds 128 item states, ten bytes
                // of list metadata, then up to 128 two-byte item numbers.
                if (list[1] || list[0] > 128) return false;
                for (int i = 0; i < list[0]; ++i)
                    if (list[10+2*i] >= 128 || list[11+2*i]) return false;
                return true;
            };
            if (!valid(state+0x10fb) || (state[0x1ba5] && !valid(state+0x1285))) return -1;
            filter(state+0x10fb);
            if (state[0x1ba5]) filter(state+0x1285);
        }
        *header = 1;
    }
    return 0;
}
}
