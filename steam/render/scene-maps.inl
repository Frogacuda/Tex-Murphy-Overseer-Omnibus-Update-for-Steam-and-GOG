// Map lists are little-endian and may begin at an odd byte offset.
// Check the whole sequence before publishing any part of it to the script VM.
namespace sceneMaps {
struct Cursor {
    const unsigned char *p;
    unsigned left;

    bool skip(unsigned n) {
        if (n > left) return false;
        p += n;
        left -= n;
        return true;
    }
    bool list(unsigned width, unsigned slots, bool pairs = false) {
        while (slots-- && left >= width) {
            bool end = p[0] == 255 && (width == 1 || p[1] == 255);
            skip(width);
            if (end) return true;
            if (pairs && !skip(width)) return false;
        }
        return false;
    }
};

inline bool valid(const unsigned char *data, unsigned length, bool room) {
    Cursor c{data, length};
    if (room) {
        // The loader writes seven pose words at byte 8 before parsing.
        if (length < 36) return false;
        unsigned offset;
        memcpy(&offset, data + 4, sizeof(offset));
        if (offset < 36 || !c.skip(offset)) return false;
    }
    if (!c.list(2, length / 2) || !c.list(2, length / 2) || !c.skip(2)) return false;
    if (room && (!c.skip(2) || !c.list(1, 110))) return false;
    if (!c.list(2, 200, true) || !c.list(2, 200, true)) return false;
    return !room || (c.list(1, 80) && c.list(1, 80) && c.list(2, 255));
}
}

// First field of each 12-byte track record is its current state.
extern "C" void __fastcall SetSceneTrackFlag(P player, void *, int index, int flag)
{
    P tracks = at<P>(player, 0xb4);
    if (!tracks || index < 0 || index >= at<int>(tracks, 4)) return;
    P records = at<P>(tracks, 0x14);
    if (!records) return;
    int &state = at<int>(records, 12 * index);
    state = flag && !state ? -1 : flag;
}
