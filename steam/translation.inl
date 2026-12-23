#include "translation.h"
#include "render/images/gif-image.h"
#include "fax-text.h"
#include "language-archive.h"
#include <map>
#include <string_view>
#include <cstdio>
#include <cstring>
#include <vector>

namespace translation {
namespace {
using Text = std::string_view;
struct Pack {
    const char *code = "en";
    unsigned embedded = 0;
    std::map<std::string,std::string,std::less<>> entries;
    char scene[4]{};
    languageArchive::Archive archive;
    char path[64]{};
};
Pack pack;
const char *leaf(const char *path) {
    const char *name = path;
    for (; *path; ++path) if (*path == '/' || *path == '\\') name = path+1;
    return name;
}

const char *lookup(const char *key, size_t limit) noexcept {
    auto it = pack.entries.find(key);
    if (it == pack.entries.end() || it->second.size() > limit) return nullptr;
    return it->second.c_str();
}

// The original fonts address one glyph per byte. Reject lossy conversion.
std::string decode(Text raw, bool article) {
    if (raw.empty() || raw.size()>(article ? 65536 : 8192) || raw.find('\0')!=Text::npos) return {};
    int capacity=article ? 16384 : 2048;
    std::vector<wchar_t> wide(capacity);
    int n = MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,raw.data(),int(raw.size()),wide.data(),capacity);
    std::vector<char> bytes(capacity);
    BOOL lost = FALSE;
    int size = WideCharToMultiByte(1252,WC_NO_BEST_FIT_CHARS,wide.data(),n,bytes.data(),capacity,nullptr,&lost);
    if (!size || lost) return {};
    std::string result;
    for (int i=0;i<size;++i) {
        char value=bytes[i];
        if (static_cast<unsigned char>(value)<32) return {};
        if (value=='\\' && i+1<size) {
            switch(bytes[i+1]) {
            case 'n': value='\n'; ++i; break;
            case 'r': value='\r'; ++i; break;
            case 't': value='\t'; ++i; break;
            case '\\': ++i; break;
            }
        }
        result+=value;
    }
    if (result.find_first_not_of(" \t\r\n\xa0")==std::string::npos) return {};
    return result;
}
void parse(Pack &p,Text data) {
    if (data.substr(0,3)=="\xef\xbb\xbf") data.remove_prefix(3);
    while (!data.empty()) {
        auto end=data.find('\n');
        auto row=data.substr(0,end);
        data.remove_prefix(end==Text::npos ? data.size() : end+1);
        if (!row.empty() && row.back()=='\r') row.remove_suffix(1);
        auto tab=row.find('\t');
        if (row.empty() || row.front()=='#' || !tab || tab>80) continue;
        auto key=row.substr(0,tab);
        if (key.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._")!=Text::npos) continue;
        auto value=decode(row.substr(tab+1),key.substr(0,5)=="HELP-");
        if (!value.empty()) p.entries.emplace(std::string(key),std::move(value));
    }
}
void select(Pack &p, Text args) {
    while (!args.empty()) {
        auto start=args.find_first_not_of(" \t");
        if (start==Text::npos) break;
        args.remove_prefix(start);
        bool quoted=false;
        size_t n=0;
        for (;n<args.size();++n) {
            if (args[n]=='"') quoted=!quoted;
            if (!quoted && (args[n]==' ' || args[n]=='\t')) break;
        }
        auto token=args.substr(0,n);
        args.remove_prefix(n);
        if (n==4 && token.front()=='"' && token.back()=='"') token=token.substr(1,2);
        if (token.size()!=2 || token[0]!='-') continue;
        switch(token[1]) {
        case 'f': case 'F': p.code="fr"; p.embedded=1; break;
        case 'g': case 'G': p.code="de"; p.embedded=2; break;
        case 'i': case 'I': p.code="it"; p.embedded=0; break;
        case 's': case 'S': p.code="es"; p.embedded=0; break;
        }
    }
}
struct File {
    FILE *fp;
    explicit File(const char *path):fp(std::fopen(path,"rb")) {}
    ~File() { if(fp) std::fclose(fp); }
};
}
bool active() noexcept { return pack.code[0]!='e' || pack.code[1]!='n'; }
unsigned track() noexcept { return pack.embedded; }
void initialize(const char *arguments) noexcept {
    pack=Pack{};
    select(pack,arguments ? arguments : "");
    if (!active()) return;
    try {
        sprintf_s(pack.path,"DATA\\LANG\\%s.zip",pack.code);
        File input(pack.path);
        if (!input.fp) return;
        if (!pack.archive.open(input.fp,pack.code)) {
            diagnostics::log("Invalid language pack %s",pack.code);
            return;
        }
        std::vector<unsigned char> data;
        if (pack.archive.load(input.fp,"text.tsv",data))
            parse(pack,Text(reinterpret_cast<const char *>(data.data()),data.size()));
        diagnostics::log("Language %s, %u overrides",pack.code,unsigned(pack.entries.size()));
    } catch (...) {
        pack.entries.clear();
        diagnostics::log("Could not load language overrides");
    }
}

void resource(int id, char *english, int capacity) noexcept {
    if (pack.entries.empty() || !english || capacity<=1 || !*english) return;
    // Puzzle operands (including numeric locks and chess moves) are game
    // data. Never replace the canonical values used to validate a save.
    if (id>=400 && id<700 && !(id>=630 && id<=634)) return;
    char key[40];
    sprintf_s(key,"STR-%d",id);
    const char *value=lookup(key,capacity-1);
    if (!value) return;
    Text source(english), target(value);
    // Travel captions take one room name in a 128-byte buffer.
    if (id==16017 || id==16018) {
        auto travel=[](Text s) {
            auto pos=s.find('%');
            return s.size()<128 && pos!=Text::npos && s.substr(pos,2)=="%s" &&
                   s.find('%',pos+2)==Text::npos && s.find_first_of("^\r\n\t\\")==Text::npos;
        };
        if (!travel(source) || !travel(target)) return;
    } else if (source.find_first_of("%^")!=Text::npos || target.find_first_of("%^")!=Text::npos) return;
    if (std::count(source.begin(),source.end(),'~')!=std::count(target.begin(),target.end(),'~')) return;
    if (id >= 9001 && id <= 9031 && source.find('~') != Text::npos) {
        auto fields = fax::split(target);
        if (fields.subject.empty() || fields.body.empty()) return;
    }
    if (id == 9032 && source.find('\n') != Text::npos && target.find('\n') == Text::npos) return;
    if (target.substr(0,7)=="Invalid") return;
    if (id>=630 && id<=634 && (target.size()>20 || target.find_first_not_of(
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ")!=Text::npos)) return;
    if (id>=4000 && id<7000 && target.size()>48) return;
    if (id>=10000 && id<12000 && target.size()>64) return;
    memcpy(english,value,target.size()+1);
}
void script(const char *name) noexcept {
    pack.scene[0]=0;
    if (!name || strlen(name)!=7 || (name[0]!='C' && name[0]!='c') ||
        name[1]<'0' || name[1]>'9' || name[2]<'0' || name[2]>'9' || _stricmp(name+3,".dat")) return;
    sprintf_s(pack.scene,"C%c%c",name[1],name[2]);
}
const char *line(const unsigned char *base, const char *english, unsigned limit) noexcept {
    if (!*pack.scene || pack.entries.empty() || !base || !english || !*english) return english;
    const auto offset=reinterpret_cast<uintptr_t>(english)-reinterpret_cast<uintptr_t>(base);
    if (offset>65535) return english;
    char key[32];
    sprintf_s(key,"%s-%04X",pack.scene,unsigned(offset));
    const char *value=lookup(key,limit);
    return value && !strpbrk(value,"^\r\n\t%") ? value : english;
}
bool answer(int id,const char *english,const char *typed) noexcept {
    if (english && !_stricmp(english,typed)) return true;
    if (pack.entries.empty()) return false;
    bool rows=id>=640 && id<=645;
    bool board=id>=500 && id<=507;
    if (!rows && !board && id!=540 && id!=510 && !(id>=620 && id<=623)) return false;
    char key[32];
    sprintf_s(key,"STR-%d",id);
    const char *value=lookup(key,rows ? 25 : board ? 9 : id==540 ? 15 : id==510 ? 5 : 18);
    if (!value || (id==510 && strlen(value)!=5)) return false;
    if (rows) return strspn(value,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ")==strlen(value)
                  && !_stricmp(value,typed);
    if (board) {
        size_t length=strlen(value);
        return strspn(value,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")==length &&
               !_strnicmp(value,typed,length) && typed[length+strspn(typed+length," ")]==0;
    }
    return strspn(value,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")==strlen(value) &&
           !_stricmp(value,typed);
}
// The help system tokenizes its input. Callers copy both fields before use.
const char *help(int id,bool title) noexcept {
    if (pack.entries.empty() || unsigned(id)>1000) return nullptr;
    char key[40];
    sprintf_s(key,"HELP-%d-%s",id,title ? "title" : "body");
    const char *text=lookup(key,title ? 255 : 16384);
    if (!text) return nullptr;
    if (title) return strpbrk(text,"\r\n\t") ? nullptr : text;
    if (*text!='\n' && strncmp(text,"\\*|",3)) return nullptr;
    return text;
}
// UI translations are display text only. Never pass format strings or
// game markup from a pack to a window control.
const char *compatibilityWarning() noexcept {
    const char *text=lookup("OV-startup-31-0",1800);
    return text && !strpbrk(text,"%^\t") ? text : nullptr;
}
const char *ui(const char *key, const char *english, unsigned limit) noexcept {
    const char *value=lookup(key,limit);
    return value && !strpbrk(value,"%^\r\n\t") ? value : english;
}
void dialog(int id,int index,char *caption) noexcept {
    if (!caption || !*caption || pack.entries.empty()) return;
    char key[64];
    if (index<0) sprintf_s(key,"DLG-%d-title",id);
    else {
        bool modern=id==1024 || id==1025 || id==1047 || id==1026 || id==1022;
        sprintf_s(key,"%s-%d-%d",modern ? "OV" : "DLG",id,index);
    }
    const char *label=lookup(key,127);
    if (label && !strpbrk(label,"%^\r\n\t") && !strchr(caption,'%')) strcpy_s(caption,256,label);
}
const char *cue(const char *path,unsigned number) noexcept {
    if (pack.entries.empty()) return nullptr;
    auto name=leaf(path);
    if (strlen(name)>48) return nullptr;
    char key[80];
    sprintf_s(key,"%s-EN-%03u",name,number);
    _strupr_s(key);
    return lookup(key,480);
}

// Apply only after decoding the original. A bad overlay cannot invalidate
// dimensions, palette storage, or the original image's lifetime.
void picture(const char *path,const char *member,int width,int height,
             unsigned char *pixels,unsigned char *palette,
             GifDecoder &decoder,const gif_image::Functions &fn) noexcept try {
    if (pack.archive.entries.empty() || !path || !pixels || !palette || width<=0 || width>4096 || height<=0 || height>4096) return;
    const char *file=leaf(path);
    char key[96];
    if (member && !_strnicmp(member,"EXAM.",5)) { file=member; member=nullptr; }
    if (member) {
        const char *dot=strrchr(file,'.');
        if (!dot || _stricmp(dot,".ls") || dot-file>20 || strlen(member)>48) return;
        sprintf_s(key,"%.*s-%s",int(dot-file),file,member);
    } else {
        if (_strnicmp(file,"EXAM.",5) || strlen(file)!=8 || strspn(file+5,"0123456789")!=3) return;
        sprintf_s(key,"ITEM-%s",file+5);
    }
    if (strpbrk(key,"\\/:")) return;
    _strupr_s(key);
    char name[160];
    const char *suffix=strrchr(key,'.');
    sprintf_s(name,"art/%s%s",key,suffix && !strcmp(suffix,".GIF") ? "" : ".GIF");
    if (pack.archive.entries.count(name)) {
        File in(pack.path);
        std::vector<unsigned char> data;
        if (pack.archive.load(in.fp,name,data))
            gif_image::overlay(decoder,fn,data,width,height,pixels,palette);
        return;
    }
    sprintf_s(name,"art/%s.bmp",key);
    if (!pack.archive.entries.count(name)) return;
    File in(pack.path);
    std::vector<unsigned char> data;
    if (!pack.archive.load(in.fp,name,data) || data.size()<1078) return;
    BITMAPFILEHEADER fileHeader{};
    BITMAPINFOHEADER info{};
    RGBQUAD rgb[256]{};
    memcpy(&fileHeader,data.data(),sizeof fileHeader);
    memcpy(&info,data.data()+sizeof fileHeader,sizeof info);
    if (fileHeader.bfType!=0x4d42 || info.biSize!=sizeof info ||
        info.biWidth!=width || (info.biHeight!=height && info.biHeight!=-height) ||
        info.biPlanes!=1 || info.biBitCount!=8 || info.biCompression!=BI_RGB ||
        (info.biClrUsed && info.biClrUsed!=256) || fileHeader.bfOffBits<1078 ||
        fileHeader.bfOffBits>data.size()) return;
    int stride=(width+3)&~3;
    if (size_t(stride*height)>data.size()-fileHeader.bfOffBits) return;
    memcpy(rgb,data.data()+sizeof fileHeader+sizeof info,sizeof rgb);
    const auto image=data.data()+fileHeader.bfOffBits;
    for (int i=0;i<256;++i) {
        palette[i*3]=rgb[i].rgbRed;
        palette[i*3+1]=rgb[i].rgbGreen;
        palette[i*3+2]=rgb[i].rgbBlue;
    }
    for (int y=0;y<height;++y)
        memcpy(pixels+y*width,image+(info.biHeight<0 ? y : height-1-y)*stride,width);
} catch (...) {}
}
