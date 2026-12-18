// Combine the reserved game layout with the MSVC host. Native RVAs stay
// unchanged so stack unwinding, TLS, breakpoints and PDB lookups still work.
constexpr U base=0x400000, extra=0x1f4000, runtimeStart=0x201000;
struct Section {
    string name;
    U va, length, flags;
    Buffer bytes;
};
struct Image {
    Buffer file;
    U opt;
    vector<Section> sections;
    explicit Image(Buffer bytes):file(move(bytes)),opt(file.read(60)+24){
        CHECK(file.word(opt)==0x10b && file.read(opt+28)==base);
        for(U i=0;i<file.word(opt-18);++i){
            U p=opt+224+i*40;
            sections.push_back({file.str(p,8),file.read(p+12),file.read(p+8),file.read(p+36),
                                file.slice(file.read(p+20),file.read(p+16))});
        }
    }
    U raw(U va) const{
        U p=opt+224;
        for(auto& s:sections){
            if(va>=s.va && va-s.va<s.bytes.size())return file.read(p+20)+va-s.va;
            p+=40;
        }
        throw runtime_error("Unmapped RVA "+to_string(va));
    }
};
struct Layout {
    Buffer game=Buffer(extra), data=Buffer(4);
    map<string,U> symbols,slots,musicStack;
    set<U> relocs;
    map<U,U> redirected;
    vector<pair<U,U>> removed;
    explicit Layout(fs::path path){
        istringstream lines(readText("host.map"));
        regex pattern(R"(^\s+0007:[\da-fA-F]+\s+[_@](\w+)(?:@\d+)?\s+([\da-fA-F]+)\s+(?:f\s+)?(?:game|music|adapter|host)\.obj\s*$)");
        regex music(R"(^\s+0007:[\da-fA-F]+\s+_(\w+)@(\d+)\s+[\da-fA-F]+\s+f\s+music\.obj\s*$)");
        const set<string> helpers{
#define CRT_ENTRY(name, va, symbol) #symbol,
#include "../steam/game/runtime-entries.inc"
#undef CRT_ENTRY
#define STATIC_SERVICE(va, symbol) #symbol,
#define GAME_SERVICE(va, name)
#include "../steam/game/runtime-services.inc"
#undef GAME_SERVICE
#undef STATIC_SERVICE
        };
        regex crt(R"(^\s+0007:[\da-fA-F]+\s+(\w+)\s+([\da-fA-F]+)\s+f\s+(?:LIBCMT|libvcruntime|libucrt):\S+\.obj\s*$)",regex::icase);
        string line;
        while(getline(lines,line)){
            smatch m;
            if(regex_match(line,m,crt) && helpers.count(m[1].str()))
                CHECK(symbols.emplace(m[1].str(),number(m[2].str())).second);
            if(regex_match(line,m,music)) musicStack[m[1].str()]=U(stoul(m[2].str()));
            if(regex_match(line,m,pattern)) symbols[m[1].str()]=number(m[2].str());
        }
        CHECK(!symbols.empty());
        auto list=JsonArray::Parse(json(path/"relocations.json"));
        for(auto item:list)relocs.insert(U(item.GetNumber()));
        data.set(0,800);
    }
    U reserve(U n){U start=alignUp(U(data.size()));CHECK(start+n<=runtimeStart-extra);data.resize(start+n);return start;}
    U address(string name){
        auto it=symbols.find(name);
        require(it!=symbols.end() && it->second>=base+runtimeStart,"Missing host symbol "+name);
        return it->second;
    }
    void bind(string name){
        U p=reserve(4);data.set(p,address(name));relocs.insert(extra+p);
        CHECK(slots.emplace(name,base+extra+p).second);
    }
    void retire(U first,U end){
        removed.emplace_back(first,end);
        game.zero(first-base,end-first);
        relocs.erase(relocs.lower_bound(first-base),relocs.lower_bound(end-base));
    }
    // VC4 stored a private unwind map after the function descriptor.
    // Only remove records with no handlers and no external cleanup targets.
    void discardUnwind(U info,U first,U end){
        U p=info-base;
        CHECK(info>=0x52a000 && info<0x540000 && game.read(p)==0x19930520);
        U states=game.read(p+4);
        CHECK(states && states<=128 && game.read(p+8)==info+32 && relocs.count(p+8));
        for(U i=12;i<32;i+=4) CHECK(!game.read(p+i));
        for(U i=0;i<states;++i){
            U record=p+32+8*i, target=game.read(record+4);
            CHECK(game.read(record)==U(-1) || game.read(record)<i);
            if(target) CHECK(target>=first && target<end && relocs.count(record+4));
        }
        retire(info,info+32+8*states);
    }
    void branch(U p,U target,Byte op){game.at(p-base)=op;game.set(p-base+1,target-p-5);}
    void call(U p,string n){branch(p,address(n),0xe8);}
    void call(U p,U to){branch(p,to,0xe8);}
    void jump(U p,string n){branch(p,address(n),0xe9);}
    void jump(U p,U to){branch(p,to,0xe9);}
    void pointer(U p,string name){game.set(p-base,address(name));}
    void slot(U p,string name){game.set(p-base,slots.at(name));}
    void fix(U p){CHECK(relocs.insert(p-base).second);}
    void unfix(U p){CHECK(relocs.erase(p-base)==1);}
    // Virtual methods and callbacks retain stable addresses in game tables.
    void redirect(U entry, string name){
        bind(name);
        edit(entry,"0000","ff25");
        slot(entry+2,name);
        fix(entry+2);
        CHECK(redirected.emplace(entry,slots.at(name)).second);
    }
    void fill(U p,U n,Byte v){game.bounds(p-base,n);fill_n(game.begin()+(p-base),n,v);}
    void edit(U p,string before,string after){
        auto a=unhex(before),b=unhex(after);
        require(a.size()==b.size() && game.slice(p-base,U(a.size()))==a,"Unexpected bytes at "+to_string(p));
        game.copyAt(p-base,b);
    }
    struct Control {const char* prefix; const wchar_t* text;};
    void dialog(U id,U start,U size,U entry,U head,initializer_list<Control> controls){
        require(game.read(entry)==start && game.read(entry+4)==size,"Dialog layout "+to_string(id));
        game.half(start+8,U(controls.size()));
        game.zero(start+head,size-head);
        U off=start+head;
        set<U> ids;
        for(auto& c:controls){
            auto prefix=unhex(c.prefix);
            U key=prefix.word(16);
            CHECK(key==65535 || ids.insert(key).second);
            off=alignUp(off);
            U n=U(wcslen(c.text))*2;
            CHECK(off+prefix.size()+n+4<=start+size);
            game.copyAt(off,prefix);off+=U(prefix.size());
            memcpy(game.data()+off,c.text,n);off+=n+4;
        }
        CHECK(ids.count(1)&&ids.count(2));
        game.set(entry+4,off-start);
    }
    // The old CRT occupies a contiguous range including the Steam-only
    // implementations. Keep only standalone C++ methods and entry jumps.
    void replaceRuntime(){
        constexpr U first=0x5182d8, end=0x5277c0;
        map<U,U> local;
        for(auto item:JsonArray::Parse(json("../../steam/layout/methods.json"))){
            auto row=item.GetObject();
            local.emplace(number(text(row,L"va")),value(row,L"size"));
        }
        set<U> entries;
        vector<pair<U,U>> keep;
#define LOCAL_SERVICE(va, name) keep.emplace_back(va,va+local.at(va));
#include "../steam/game/runtime-local.inc"
#undef LOCAL_SERVICE
        U cursor=first;
        auto discard=[&](U stop){
            CHECK(cursor<=stop && stop<=end);
            std::fill(game.begin()+cursor-base,game.begin()+stop-base,0xcc);
            relocs.erase(relocs.lower_bound(cursor-base),relocs.lower_bound(stop-base));
        };
        for(auto [a,b]:keep){
            discard(a);
            CHECK(entries.insert(a).second);
            cursor=b;
        }
        discard(end);
        auto bindEntry=[&](U va,string symbol){
            CHECK(va>=first && va+5<=end && entries.insert(va).second);
            for(U i=0;i<5;++i)CHECK(game.at(va-base+i)==0xcc);
            jump(va,symbol);
        };
#define CRT_ENTRY(name, va, symbol) bindEntry(va,#symbol);
#include "../steam/game/runtime-entries.inc"
#undef CRT_ENTRY
#define STATIC_SERVICE(va, symbol) bindEntry(va,#symbol);
#define GAME_SERVICE(va, name) bindEntry(va,#name);
#include "../steam/game/runtime-services.inc"
#undef GAME_SERVICE
#undef STATIC_SERVICE
        // Only CRT-private tables may lose function pointers. Preserve game
        // vtables (purecall), SEH registrations and the constructor array.
        for(auto it=relocs.begin();it!=relocs.end() && *it<extra;){
            U p=*it, target=game.read(p);
            if(target<first || target>=end || entries.count(target)){++it;continue;}
            U va=p+base;
            CHECK((va>=0x52f4e8 && va<0x52f5a8) || va==0x539004 ||
                  (va>=0x539068 && va<=0x53907c) || (va>=0x561c60 && va<0x563800));
            game.set(p,0);
            it=relocs.erase(it);
        }
        for(U p=0x139008;p<0x139060;p+=4)
            CHECK(relocs.count(p) && game.read(p)>=base+0x1000 && game.read(p)<first);
    }
    void apply(){
        #include "Dialogs.inc"
        #include "Bindings.inc"
        for(U p:relocs)if(p<extra){
            U target=game.read(p);
            for(auto [first,last]:removed)
                if(target>=first&&target<last)CHECK(game.word(target-base)==0x25ff);
        }
    }
};

// Add RT_MANIFEST to the existing resource tree, shifting the other directories.
void manifest(Section& section,const Buffer& xml){
    Buffer& b=section.bytes;
    U count=b.word(12)+b.word(14),slot=16+count*8;
    CHECK(b.read(slot-8)==14);
    b.insert(b.begin()+slot,8,0);
    U type=U(b.size()),name=type+24,entry=name+24,payload=entry+16;
    b.resize(payload+xml.size());
    CHECK(alignUp(U(b.size()),512)<=section.length);
    set<U> visited;
    auto shift=[&](auto& recurse,U dir,int depth)->void{
        if(!visited.insert(dir).second)return;
        U n=b.word(dir+12)+b.word(dir+14);
        for(U i=0;i<n;++i){
            U p=dir+16+8*i,key=b.read(p),child=b.read(p+4);
            if(key>>31)b.set(p,key+8);
            b.set(p+4,child+8);
            U next=(child&0x7fffffff)+8;
            if(child>>31)recurse(recurse,next,depth+1);
            else{CHECK(depth==2);b.set(next,b.read(next)+8);}
        }
    };
    shift(shift,0,0);
    b.half(14,b.word(14)+1);
    b.set(slot,24);b.set(slot+4,0x80000000|type);
    b.half(type+14,1);b.set(type+16,1);b.set(type+20,0x80000000|name);
    b.half(name+14,1);b.set(name+20,entry);b.set(entry,section.va+payload);
    b.set(entry+4,U(xml.size()));b.copyAt(payload,xml);
}
string lower(string s){for(auto& c:s)c=char(tolower((unsigned char)c));return s;}
using Descriptor=array<U,5>;
vector<Descriptor> imports(Layout& l,JsonArray rows,Image& host){
    vector<Descriptor> result;
    Buffer& b=l.game;
    for(auto row:rows){
        auto r=row.GetArray();
        Descriptor d{};
        for(U i=0;i<5;++i)d[i]=U(r.GetNumberAt(i));
        string dll=lower(b.str(d[3]));
        if(dll=="texdll.dll")continue;
        bool discard=dll=="ddraw.dll"||dll=="smackw32.dll"||dll=="avifil32.dll"||dll=="msvfw32.dll";
        if(!discard&&dll!="winmm.dll"&&dll!="ole32.dll"){result.push_back(d);continue;}
        // Preserve original IAT positions by splitting around retired device APIs.
        vector<U> group;
        U first=0;
        auto flush=[&]{
            if(group.empty())return;
            U p=l.reserve(4*U(group.size()+1));
            result.push_back({extra+p,0,0,d[3],first});
            for(U hint:group){l.data.set(p,hint);p+=4;}
            group.clear();
        };
        for(U i=0;U hint=b.read(d[0]+i);i+=4){
            U iat=d[4]+i;
            string fn=b.str(hint+2);
            if(discard||lower(fn).starts_with("waveout")||fn=="CoCreateInstance"||
               fn=="mciSendCommandA"||fn=="mciGetErrorStringA"){
                flush();b.zero(hint,2+U(fn.size()));b.set(iat,0);
                if(discard)b.set(d[0]+i,0);
            }else{
                if(group.empty())first=iat;
                group.push_back(hint);
            }
        }
        flush();if(discard)b.zero(d[3],U(dll.size()));
    }
    for(U p=host.raw(host.file.read(host.opt+104));host.file.read(p+12);p+=20)
        result.push_back(host.file.get<Descriptor>(p));
    result.push_back({});
    return result;
}

Buffer relocations(Image& host,set<U>& sites){
    auto& f=host.file;
    U pos=host.raw(f.read(host.opt+136)),end=pos+f.read(host.opt+140);
    while(pos<end){
        U len=f.read(pos+4);
        CHECK(len>=8 && len<=end-pos);
        for(U q=pos+8;q<pos+len;q+=2){
            U w=f.word(q);if(!w)continue;
            U target=f.read(pos)+(w&4095);
            CHECK(w>>12==3 && target>=runtimeStart);
            sites.insert(target);
        }
        pos+=len;
    }
    Buffer result;
    U page=~0u,start=0;
    for(U a:sites){
        if(page!=(a&~4095u)){
            page=a&~4095u;start=alignUp(U(result.size()));
            result.resize(start+8);result.set(start,page);
        }
        result.resize(result.size()+2);
        result.half(U(result.size())-2,0x3000+a-page);
        result.set(start+4,alignUp(U(result.size())-start));
    }
    result.resize(alignUp(U(result.size())));
    return result;
}
void compose(fs::path root){
    Image host(load("host.exe"));
    auto dir=root/"steam/data";
    auto metadata=JsonObject::Parse(json(dir/"layout.json"));
    Layout l(dir);
    vector<Section> sections;
    for(auto item:metadata.GetNamedArray(L"sections")){
        auto s=item.GetObject();
        U va=value(s,L"va"),n=value(s,L"size");
        auto name=text(s,L"name");
        Buffer bytes=load(name==".text"?fs::path("game.text"):dir/text(s,L"file"));
        CHECK(name==".text"?bytes.size()==0x128fc2:bytes.size()==n);
        l.game.copyAt(va,bytes);
        sections.push_back({name,va,value(s,L"length"),value(s,L"flags"),Buffer(n)});
    }
    CHECK(sections.size()==5 && sections.back().name==".rsrc");
    // Check the two placement outputs belong to the same build.
    vector<U> callTargets;
    istringstream changes(readText("game.fixups"));
    string hash;
    CHECK(bool(changes>>hash));
    CHECK(hash==digest(l.game.data()+sections.front().va,0x128fc2));
    // Erase obsolete raster relocations before inserting current COFF fixups.
    l.relocs.erase(l.relocs.lower_bound(methodBank-base),l.relocs.lower_bound(methodBankEnd-base));
    while(changes>>ws && !changes.eof()){
        U site;
        string kind;
        CHECK(bool(changes>>kind>>site));
        CHECK(site>=base+0x1000 && site<=base+0x129fc2-4);
        if(kind=="call")callTargets.push_back(site);
        else{CHECK(kind=="data");l.fix(site);}
    }
    l.apply();
    CHECK(l.symbols.count("gameOpen"));
    l.replaceRuntime();
    auto hostEntry=[&](U va,string name){
        CHECK(l.game.at(va-base)==0xcc);
        l.jump(va,name);
    };
#define DIALOG(name, va, bytes, flag, mode, ctor, run, dtor) hostEntry(va,#name);
#include "../steam/ui/dialogs.inc"
#undef DIALOG
#define FINISH(name, va, table, base) hostEntry(va,"finish" #name);
#include "../steam/ui/finish-views.inc"
#undef FINISH
#define SURFACE(bits, vt, blank, buffer, rows, wrap, create, createRows) \
    hostEntry(blank,"pixelBlank" #bits); \
    hostEntry(buffer,"pixelBuffer" #bits); \
    hostEntry(rows,"pixelRows" #bits); \
    hostEntry(wrap,"pixelWrap" #bits); \
    hostEntry(create,"pixelCreate" #bits); \
    hostEntry(createRows,"pixelCreateRows" #bits);
#include "../steam/ui/surfaces.inc"
#undef SURFACE

    // Resolve through the final image so redirects and runtime bridges count.
    for(U target:callTargets){
        auto op=l.game.at(target-base);
        require(op!=0 && op!=0xcc,"Call into unassigned slot "+to_string(target));
    }
    // Exported UI methods may be reached by name even without an internal
    // caller. An export table stores RVAs and is invisible to the relocation scan.
    U exportDirectory=U(metadata.GetNamedArray(L"exports").GetNumberAt(0));
    U functionCount=l.game.read(exportDirectory+20);
    U addresses=l.game.read(exportDirectory+28);
    // Drop the retired internal queue API. Keep all other export ordinals stable.
    U nameCount=l.game.read(exportDirectory+24);
    U names=l.game.read(exportDirectory+32),ordinals=l.game.read(exportDirectory+36);
    set<U> queueExports{0x4c7f13,0x4c7f3d,0x4c7f67};
    U kept=0;
    for(U i=0;i<nameCount;++i){
        U name=l.game.read(names+4*i),ordinal=l.game.word(ordinals+2*i);
        CHECK(ordinal<functionCount);
        U entry=addresses+4*ordinal;
        if(queueExports.erase(base+l.game.read(entry))){
            l.game.set(entry,0);
            continue;
        }
        l.game.set(names+4*kept,name);
        l.game.half(ordinals+2*kept,ordinal);
        ++kept;
    }
    CHECK(queueExports.empty());
    l.game.set(exportDirectory+24,kept);
    l.game.zero(names+4*kept,4*(nameCount-kept));
    l.game.zero(ordinals+2*kept,2*(nameCount-kept));
    for(U i=0;i<functionCount;++i){
        U target=l.game.read(addresses+4*i)+base;
        for(auto [first,last]:l.removed){
            if(target<first || target>=last) continue;
            // An exported method keeps its RVA only if that exact entry
            // dispatches through the declared, relocated host slot.
            auto it=l.redirected.find(target);
            CHECK(it!=l.redirected.end() && l.game.word(target-base)==0x25ff &&
                  l.relocs.count(target-base+2) && l.game.read(target-base+2)==it->second);
        }
    }
    auto desc=imports(l,metadata.GetNamedArray(L"imports"),host);
    U length=U(desc.size()*20),directory=l.reserve(length);
    memcpy(l.data.data()+directory,desc.data(),length);
    for(auto& s:sections)s.bytes=l.game.slice(s.va,U(s.bytes.size()));
    sections.front().length=U(sections.front().bytes.size());
    sections.back().length=extra-sections.back().va;
    manifest(sections.back(),load(root/"distribution/OVERSEER.EXE.manifest"));
    sections.push_back({".ovdata",extra,runtimeStart-extra,0xc0000040,move(l.data)});
    // Replace the reserved sections in place. Debug symbols use section indices.
    auto slots=sections.size();
    CHECK(host.sections.size()>slots);
    for(size_t i=0;i<slots;++i){
        auto& slot=host.sections[i];
        CHECK(slot.name==".slot"+to_string(i) && slot.va==sections[i].va);
        CHECK(all_of(slot.bytes.begin(),slot.bytes.end(),[](Byte b){return b==0;}));
    }
    CHECK(host.sections[slots].name==".runtime" && host.sections[slots].va==runtimeStart);
    sections.insert(sections.end(),host.sections.begin()+slots,host.sections.end());
    auto& rel=sections.back();
    CHECK(rel.name==".reloc");
    rel.bytes=relocations(host,l.relocs);rel.length=U(rel.bytes.size());

    U opt=host.opt;
    Buffer out=host.file.slice(0,opt+224);
    out.resize(alignUp(U(out.size()+40*sections.size()),512));
    out.half(opt-18,U(sections.size()));
    auto set=[&](U off,U n){out.set(opt+off,n);};
    set(20,0x1000);set(24,0x12a000);set(56,alignUp(rel.va+rel.length,4096));
    set(60,U(out.size()));set(64,0);
    auto exports=metadata.GetNamedArray(L"exports");
    set(96,U(exports.GetNumberAt(0)));set(100,U(exports.GetNumberAt(1)));
    set(104,extra+directory);set(108,length);
    set(112,sections[4].va);set(116,U(sections[4].bytes.size()));
    set(136,rel.va);set(140,rel.length);
    // Retain the debug directory only for a host with CodeView symbols.
    bool symbols=false;
    U debugRva=host.file.read(opt+144), debugSize=host.file.read(opt+148);
    CHECK(debugSize%28==0);
    for(U i=0;i<debugSize;i+=28)
        if(host.file.read(host.raw(debugRva+i)+12)==IMAGE_DEBUG_TYPE_CODEVIEW)symbols=true;
    if(!symbols){set(144,0);set(148,0);}
    U next=0x1000,exec=0,init=0,bss=0,p=224;
    for(auto& s:sections){
        require(next==s.va,"Section layout "+s.name);
        next=alignUp(s.va+s.length,4096);
        U size=alignUp(U(s.bytes.size()),512);
        CHECK(s.name.size()<=8);
        memcpy(out.data()+opt+p,s.name.data(),s.name.size());
        set(p+8,s.length);set(p+12,s.va);set(p+16,size);set(p+20,U(out.size()));set(p+36,s.flags);
        (s.flags&32?exec:init)+=size;
        if(s.length>size)bss+=s.length-size;
        out.insert(out.end(),s.bytes.begin(),s.bytes.end());
        out.resize(alignUp(U(out.size()),512));p+=40;
    }
    set(4,exec);set(8,init);set(12,bss);
    Image result(move(out));
    // CodeView stores a file offset as well as an RVA. Only the offset moves.
    auto& file=result.file;
    if(U debug=file.read(opt+144)){
        for(U i=0;i<file.read(opt+148);i+=28){
            U record=result.raw(debug+i);
            if(U rva=file.read(record+20))file.set(record+24,result.raw(rva));
        }
    }
    CHECK(file.read(opt+16)==host.file.read(opt+16));
    file.write("Overseer-Omnibus-Fix.exe");
}
