#pragma once
#include <string_view>

namespace fax {
using View = std::string_view;
struct Fields {
    View subject, heading, body;
};

inline View trim(View text) noexcept {
    constexpr char spaces[] = " \t\r\n\xa0";
    auto start = text.find_first_not_of(spaces);
    if (start == View::npos) return {};
    return text.substr(start, text.find_last_not_of(spaces) - start + 1);
}

// A report number is followed by two localized fields separated by '~'.
// Preserve multiword captions and punctuation, including French spacing.
inline Fields split(View text) noexcept {
    auto separator = text.find('~');
    if (separator == View::npos) return {};
    View subject = trim(text.substr(0, separator));
    auto number = subject.find_first_not_of("0123456789");
    if (number && number < subject.size() && subject[number] == '.')
        subject = trim(subject.substr(number + 1));
    View info = trim(text.substr(separator + 1));
    auto colon = info.find(':');
    if (colon == View::npos) return {subject, {}, info};
    return {subject, info.substr(0, colon + 1), trim(info.substr(colon + 1))};
}
}
