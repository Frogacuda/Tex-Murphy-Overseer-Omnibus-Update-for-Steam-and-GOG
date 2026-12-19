namespace listControl {
static int insertionIndex(const State &s, const char *text)
{
    if (!s.count) return 0;
    // Nonzero offsets in the retail sort select the suffix beginning at
    // the terminator for longer names. Never advance past a short name.
    auto key = [&](const char *value) { return s.sortIndex ? value + strlen(value) : value; };
    auto compare = [&](int row) {
        const char *other = reinterpret_cast<const char *>(s.items + s.offsets[row] + 8);
        int order = s.caseSort ? strncmp(key(text), key(other), s.sortLength)
                               : _strnicmp(key(text), key(other), s.sortLength);
        return s.sortDirection ? -order : order;
    };
    int low = 0, high = s.count - 1;
    while (low < high) {
        int middle = low + (high - low) / 2;
        int order = compare(middle);
        if (!order) return middle;
        if (order < 0) high = middle - 1;
        else low = middle + 1;
    }
    return low + (compare(low) > 0);
}
}

extern "C" int __fastcall AddListRow(P self, void *, const char *text, int data)
{
    using views::invoke;
    auto &s = listControl::state(self);
    if (!text) return -1;
    size_t length = strlen(text);
    if (length > size_t(INT_MAX - 9) || s.used > INT_MAX - 9 - int(length)) return -1;
    int bytes = int(length) + 9;
    while (s.memorySize - s.used < bytes) {
        if (s.memoryIncrement <= 0 || s.memorySize > INT_MAX - s.memoryIncrement) return -1;
        invoke(0x4e3b4f, self);
    }
    if (s.count == s.indexSize) invoke(0x4e3ab2, self);
    P item = s.items + s.used;
    at<int>(item, 0) = data;
    at<int>(item, 4) = 0;
    memcpy(item + 8, text, length + 1);
    int row = (self[0x2c] & 4) ? listControl::insertionIndex(s, text) : s.count;
    if (row < s.count)
        memmove(s.offsets + row + 1, s.offsets + row, (s.count - row) * sizeof(int));
    s.offsets[row] = s.used;
    s.used += bytes;
    ++s.count;
    if (s.selection >= row) ++s.selection;
    invoke(0x4e5827, self);
    return row;
}
