#pragma once
#include <vector>
#include <cstring>
#include <cstdint>
#include <algorithm>

namespace localizedCaptions {
using Byte = unsigned char;
struct Cue {
    const Byte *record;
    const char *text;
    unsigned time;
};
inline unsigned word(const Byte *p) {
    unsigned value;
    std::memcpy(&value,p,4);
    return value;
}
inline bool blank(const char *text) {
    return text[std::strspn(text," \t\r\n\xa0")]==0;
}
// The reader has checked all spans and terminators before this point.
inline std::vector<Cue> unpack(const Byte *p,int count) {
    std::vector<Cue> result;
    for (int i=0;i<count;++i,p+=word(p))
        result.push_back({p,reinterpret_cast<const char *>(p+20),word(p+4)});
    return result;
}

// Match equal timestamps as anchors. Between anchors a track can split
// one sentence into several records, omit a line, or shift a start time.
// An extra subtitle must never renumber the rest of the translator's IDs.
template<class Override>
std::vector<Byte> merge(const std::vector<Cue> &en,const std::vector<Cue> &local,
                        Override replacement,int &count) {
    std::vector<Byte> result;
    count=0;
    auto emit=[&](const Cue &cue,const char *text) {
        unsigned size=21+unsigned(std::strlen(text));
        auto old=result.size();
        result.resize(old+size);
        auto out=result.data()+old;
        std::memcpy(out,&size,4);
        std::memcpy(out+4,cue.record+4,12);
        // Feed the original selector one resolved track, including
        // English fallback records, without changing player settings.
        unsigned selected=1;
        std::memcpy(out+16,&selected,4);
        std::memcpy(out+20,text,size-20);
        ++count;
    };
    size_t e=0,l=0;
    auto pair=[&] {
        const auto &source=en[e];
        const auto &target=local[l++];
        const char *value=blank(source.text) ? nullptr : replacement(unsigned(e+1));
        if (!value) value=blank(target.text) ? source.text : target.text;
        emit(target,value);
        ++e;
    };
    while (e<en.size() || l<local.size()) {
        if (e<en.size() && l<local.size() && en[e].time==local[l].time) {
            pair();
            continue;
        }
        size_t a=e,b=l;
        while (a<en.size() && b<local.size() && en[a].time!=local[b].time) {
            if (en[a].time<local[b].time) ++a;
            else ++b;
        }
        if (a==en.size() || b==local.size()) { a=en.size(); b=local.size(); }
        while (e<a && l<b) {
            // Leave room for an unmatched earlier cue on the longer side.
            if (a-e>b-l && en[e+1].time<=local[l].time) {
                const auto &source=en[e++];
                auto value=blank(source.text) ? nullptr : replacement(unsigned(e));
                emit(source,value ? value : source.text);
            } else if (b-l>a-e && local[l+1].time<=en[e].time) {
                emit(local[l],local[l].text);
                ++l;
            } else pair();
        }
        while (e<a) {
            const auto &source=en[e++];
            auto value=blank(source.text) ? nullptr : replacement(unsigned(e));
            emit(source,value ? value : source.text);
        }
        while (l<b) { emit(local[l],local[l].text); ++l; }
    }
    return result;
}
}
