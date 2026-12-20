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
}
