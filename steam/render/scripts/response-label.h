#pragma once

namespace scriptChoice {
template<class Char>
struct Response {
    Char *text;
    int action;
};

// CHAR.LS stores the notebook and inventory actions as a separate string
// immediately before the visible label, e.g. "^1\0Ask about\0".
template<class Char>
inline Response<Char> decode(Char *record)
{
    if (record[0] == '^' && (record[1] == '1' || record[1] == '2') && record[2] == '\0')
        return {record + 3, record[1] - '0'};
    return {record, 0};
}

// Each slot consumes an offset, including the trailing empty slots in
// two-answer menus. Resume at the selector tests following the last slot.
template<class Read, class Add>
inline void readRows(int slots, Read read, Add add)
{
    for (int i = 0; i < slots; ++i) {
        const auto choice = decode(read());
        if (*choice.text) add(choice.text, choice.action);
    }
}
}
