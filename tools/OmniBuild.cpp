// Native build helper. Runs on the developer machine only.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <vector>
#pragma comment(lib,"bcrypt.lib")
#pragma comment(lib,"windowsapp.lib")
namespace fs = std::filesystem;
using namespace std;
using namespace winrt::Windows::Data::Json;
using U = uint32_t;
constexpr U methodBank=0x4fa710, methodBankEnd=0x500b30;
using H = uint16_t;
using Byte = unsigned char;
void require(bool ok, string msg) { if (!ok) throw runtime_error(msg); }
#define CHECK(x) require((x),string(__FILE__)+":"+to_string(__LINE__)+" " #x)
U alignUp(U n,U a=4) { return (n+a-1)&~(a-1); }
string readText(fs::path path) {
    ifstream f(path,ios::binary);
    require(bool(f),"Cannot open "+path.string());
    return {istreambuf_iterator<char>(f),{}};
}
void save(fs::path name,const void* data,size_t size) {
    ofstream f(name,ios::binary);
    f.write(static_cast<const char*>(data),size);
    f.close();
    require(bool(f),"Cannot write "+name.string());
}
void save(fs::path name,const string& s){save(name,s.data(),s.size());}
string digest(const void* data,size_t length){
    BCRYPT_ALG_HANDLE alg{};
    CHECK(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)==0);
    Byte hash[32];
    auto result=BCryptHash(alg,nullptr,0,(PUCHAR)data,U(length),hash,32);
    BCryptCloseAlgorithmProvider(alg,0);
    CHECK(result==0);
    string out;
    for(auto b:hash){out+="0123456789abcdef"[b>>4];out+="0123456789abcdef"[b&15];}
    return out;
}
U number(string_view str){
    U n=0;
    auto r=from_chars(str.data(),str.data()+str.size(),n,16);
    CHECK(r.ec==errc{} && r.ptr==str.data()+str.size());
    return n;
}
struct Buffer : vector<Byte> {
    using vector<Byte>::vector;
    void bounds(size_t p,size_t n)const{CHECK(p<=size() && n<=size()-p);}
    template<class T=U> T get(U p)const{
        bounds(p,sizeof(T)); T t; memcpy(&t,data()+p,sizeof(T));return t;
    }
    template<class T=U> void put(U p,T n){
        bounds(p,sizeof(T));memcpy(data()+p,&n,sizeof(T));
    }
    U read(U p)const{return get(p);}
    H word(U p)const{return get<H>(p);}
    void set(U p,U n){put<U>(p,n);}
    void half(U p,U n){CHECK(n<=65535);put<H>(p,H(n));}
    void copyAt(U p,const Buffer& b){bounds(p,b.size());copy(b.begin(),b.end(),begin()+p);}
    Buffer slice(U p,U n)const{bounds(p,n);return {begin()+p,begin()+p+n};}
    string str(U p,U maxLen=UINT32_MAX)const{
        bounds(p,1);const char* s=(const char*)data()+p;
        return {s,find(s,s+min<size_t>(size()-p,maxLen),0)};
    }
    void zero(U p,U n){bounds(p,n);fill_n(begin()+p,n,0);}
    void write(fs::path path)const{save(path,data(),size());}
};
Buffer load(fs::path path){auto s=readText(path);return {s.begin(),s.end()};}
Buffer unhex(string_view s){
    CHECK(!(s.size()%2));Buffer out;
    for(size_t i=0;i<s.size();i+=2)out.push_back(Byte(number(s.substr(i,2))));
    return out;
}
auto json(fs::path file){return winrt::to_hstring(readText(file));}
U value(JsonObject o,const wchar_t* name){return U(o.GetNamedNumber(name));}
string text(JsonObject o,const wchar_t* name){return winrt::to_string(o.GetNamedString(name));}
#include "Codecs.h"
#include "Placement.h"
#include "Image.h"
#include "Audit.h"


// LINK orders code sections ahead of ordinary data. Reserve the game
// section indices and RVAs before .runtime so host PDB references stay
// valid when compose() replaces these empty ranges with the final image.
void reserveGameSections(){
    auto layout=JsonObject::Parse(json("../../steam/data/layout.json"));
    vector<U> starts;
    for(auto item:layout.GetNamedArray(L"sections"))
        starts.push_back(value(item.GetObject(),L"va"));
    CHECK(starts.size()==5 && starts.front()==0x1000);
    starts.push_back(extra);
    starts.push_back(runtimeStart);

    IMAGE_FILE_HEADER header{};
    header.Machine=IMAGE_FILE_MACHINE_I386;
    header.NumberOfSections=H(starts.size()-1);
    U offset=sizeof(header)+header.NumberOfSections*sizeof(IMAGE_SECTION_HEADER);
    Buffer obj(offset+runtimeStart-starts.front());
    obj.put(0,header);
    for(U i=0;i<header.NumberOfSections;++i){
        CHECK(starts[i]<starts[i+1] && starts[i]%4096==0);
        IMAGE_SECTION_HEADER section{};
        string name=".slot"+to_string(i);
        memcpy(section.Name,name.data(),name.size());
        section.Characteristics=IMAGE_SCN_CNT_CODE|IMAGE_SCN_MEM_READ|
                                IMAGE_SCN_MEM_EXECUTE|IMAGE_SCN_ALIGN_16BYTES;
        section.SizeOfRawData=starts[i+1]-starts[i];
        section.PointerToRawData=offset+starts[i]-starts.front();
        obj.put(sizeof(header)+i*sizeof(section),section);
    }
    obj.write("reserve.obj");
}

void verify(fs::path folder, fs::path manifest) {
    const set<string> names{"Overseer-Omnibus-Fix.exe","Changes.txt","AC3-LICENSE.txt",
        "MPEG2-LICENSE.txt","MPEG2-NOTICE.txt","Overseer-Readme.txt"};
    set<string> found, hashes;
    for (const auto& entry : fs::directory_iterator(folder)) {
        auto name = entry.path().filename().string();
        require(entry.is_regular_file() && names.contains(name), "Unexpected file " + name);
        auto b = load(entry.path());
        hashes.insert(digest(b.data(),b.size()) + "  " + name);
        found.insert(name);
    }
    require(found == names, "Incomplete player package");
    ifstream expected(manifest);
    string line;
    while (getline(expected,line))
        require(hashes.erase(line)==1, "File changed or invalid checksum: " + line);
    require(expected.eof() && hashes.empty(), "Incomplete checksum file");
    ifstream guide(folder/"Overseer-Readme.txt"), changes(folder/"Changes.txt");
    getline(guide,line);
    getline(guide,line);
    smatch version;
    require(regex_match(line,version,regex(R"(Omnibus Fix (v[0-9]+|[0-9]+\.[0-9]+\.[0-9]+(?:-rc\.[0-9]+)?) for Windows)")),
        "Missing version in player guide");
    string notice;
    getline(changes,notice);
    require(notice=="Overseer Omnibus "+version[1].str()+" decoder notices","Decoder notice version mismatch");
    audit(folder/"Overseer-Omnibus-Fix.exe");
}

int main(int argc,char** argv) try {
    winrt::init_apartment();
    CHECK(argc>=2);
    string task=argv[1];
    if(task=="prepare")prepare();
    else if(task=="assemble"){CHECK(argc==2);assemble();reserveGameSections();}
    else if(task=="link") {CHECK(argc==3);compose(argv[2]);audit("Overseer-Omnibus-Fix.exe");}
    else if(task=="audit"){CHECK(argc==3);audit(argv[2]);}
    else if(task=="verify"){CHECK(argc==4);verify(argv[2],argv[3]);}
    else if(task=="hash"){CHECK(argc==3);auto b=load(argv[2]);cout<<digest(b.data(),b.size())<<"  "<<fs::path(argv[2]).filename().string()<<'\n';}
    else throw runtime_error("Unknown task "+task);
    return 0;
} catch(const winrt::hresult_error& e){
    cerr<<winrt::to_string(e.message())<<endl;return 1;
} catch(const exception& e){cerr<<e.what()<<endl;return 1;}
