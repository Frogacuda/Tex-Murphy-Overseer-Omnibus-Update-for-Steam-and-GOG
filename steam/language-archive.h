#pragma once
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <vector>

// Read only the small, stored ZIP subset produced by Export-Language.
// Never extract paths from a pack. The directory stays resident, images do not.
namespace languageArchive {
using Byte = unsigned char;
inline unsigned word(const Byte *p) { return p[0] | (unsigned(p[1])<<8); }
inline unsigned number(const Byte *p) { return word(p) | (word(p+2)<<16); }
inline unsigned checksum(const std::vector<Byte> &bytes) {
    unsigned crc=~0u;
    for (Byte b : bytes) {
        crc^=b;
        for (int bit=0;bit<8;++bit) crc=(crc>>1) ^ ((crc&1) ? 0xedb88320u : 0u);
    }
    return ~crc;
}
struct Entry { unsigned offset, size, crc; };
struct Archive {
    std::map<std::string,Entry,std::less<>> entries;
    static bool read(FILE *file,unsigned offset,void *dest,size_t size) {
        return !std::fseek(file,long(offset),SEEK_SET) && std::fread(dest,1,size,file)==size;
    }
    bool open(FILE *file,const char *code) {
        entries.clear();
        if (!file || std::fseek(file,0,SEEK_END)) return false;
        const long length=std::ftell(file);
        std::string comment=std::string("Overseer-lang-v1:")+code;
        if (length<22+long(comment.size()) || length>512*1024*1024) return false;
        unsigned end=unsigned(length)-22-unsigned(comment.size());
        Byte tail[64];
        if (comment.size()>42 || !read(file,end,tail,22+comment.size()) ||
            number(tail)!=0x06054b50 || number(tail+4)!=0 ||
            word(tail+8)!=word(tail+10) || word(tail+20)!=comment.size() ||
            std::memcmp(tail+22,comment.data(),comment.size())) return false;
        unsigned count=word(tail+10), dir=number(tail+16);
        if (count>8192 || dir>end || number(tail+12)!=end-dir) return false;
        unsigned pos=dir;
        decltype(entries) index;
        for (unsigned i=0;i<count;++i) {
            Byte header[46],local[30];
            if (end-pos<46 || !read(file,pos,header,46) || number(header)!=0x02014b50) return false;
            unsigned n=word(header+28), offset=number(header+42), size=number(header+24);
            unsigned span=46+n+word(header+30)+word(header+32);
            if (span>end-pos) return false;
            pos+=span;
            if (!n || n>100 || number(header+8) || word(header+34) ||
                size!=number(header+20) || offset>dir || dir-offset<30+n ||
                !read(file,offset,local,30) || number(local)!=0x04034b50 ||
                std::memcmp(local+6,header+8,22)) continue;
            char name[101]{},copy[100];
            if (!read(file,pos-span+46,name,n) || !read(file,offset+30,copy,n) ||
                std::memcmp(name,copy,n) || std::memchr(name,0,n)) continue;
            unsigned start=offset+30+n+word(local+28);
            if (start>dir || size>dir-start) continue;
            std::string_view key(name,n);
            if (key=="text.tsv") {
                if (size>8*1024*1024) continue;
            } else if (key.substr(0,4)!="art/" || key.size()<9 ||
                       (key.substr(n-4)!=".bmp" && key.substr(n-4)!=".GIF") || size>18*1024*1024) continue;
            if (!index.emplace(name,Entry{start,size,number(header+16)}).second) return false;
        }
        if (pos!=end) return false;
        entries.swap(index);
        return true;
    }
    bool load(FILE *file,const char *name,std::vector<Byte> &bytes) const {
        auto it=entries.find(name);
        if (!file || it==entries.end()) return false;
        const auto &e=it->second;
        bytes.resize(e.size);
        return e.size && read(file,e.offset,bytes.data(),bytes.size()) && checksum(bytes)==e.crc;
    }
};
}
