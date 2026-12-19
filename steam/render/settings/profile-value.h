#pragma once
#include <cstdlib>
#include <cctype>

namespace profile_io
{
inline bool parse(const char *text, int fallback, int &value)
{
    if (text[0] == '*' && !text[1])
    {
        value = fallback;
        return false;
    }
    while (std::isspace(static_cast<unsigned char>(*text))) ++text;
    if (text[0] != '0' || (text[1] != 'x' && text[1] != 'X'))
    {
        value = std::atoi(text);
        return true;
    }

    // Accumulate in an unsigned word to preserve high-bit display flags
    // and the original wraparound on overlong hexadecimal fields.
    unsigned flags = 0;
    for (text += 2; *text; ++text)
    {
        unsigned digit = unsigned(*text - '0');
        if (digit > 9)
        {
            digit = unsigned((*text | 32) - 'a');
            if (digit > 5) break;
            digit += 10;
        }
        flags = (flags << 4) | digit;
    }
    value = int(flags);
    return true;
}
}
