#pragma once
#include "../../settings.h"

namespace launcher
{
inline bool option(std::string_view args, std::string_view wanted)
{
    while (!args.empty()) {
        size_t n=0;
        bool quoted=false;
        for (; n<args.size(); ++n) {
            if (args[n]=='"') quoted=!quoted;
            if (!quoted && (args[n]==' ' || args[n]=='\t')) break;
        }
        auto token=args.substr(0,n);
        if (n>=2 && token.front()=='"' && token.back()=='"') token=token.substr(1,n-2);
        if (token.size()==wanted.size() && !_strnicmp(token.data(),wanted.data(),wanted.size())) return true;
        args.remove_prefix(n+(n<args.size()));
    }
    return false;
}

} // namespace launcher
