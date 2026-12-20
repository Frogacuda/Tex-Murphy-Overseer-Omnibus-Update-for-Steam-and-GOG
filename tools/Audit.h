// Read-only validation of the executable produced by MSVC LINK.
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
        CHECK(file.word(opt)==0x10b);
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

string lower(string s){for(auto& c:s)c=char(tolower((unsigned char)c));return s;}
void audit(fs::path file){
    Image image(load(file));
    auto& f=image.file;
    U opt=image.opt;
    auto raw=[&](U rva){return image.raw(rva);};
    auto read=[&](U rva){return f.read(raw(rva));};
    CHECK(f.read(opt+136) && (f.word(opt+70)&0x140)==0x140);
    auto executable=[&](U rva){
        for(auto& section:image.sections)
            if(rva>=section.va && rva-section.va<section.length)
                return (section.flags&IMAGE_SCN_MEM_EXECUTE)!=0;
        return false;
    };
    CHECK(executable(f.read(opt+16)));
    U exports=f.read(opt+96);
    CHECK(exports && read(exports+24)==526);
    U functions=read(exports+28),ordinals=read(exports+36);
    unsigned methods=0;
    for(U i=0;i<read(exports+24);++i){
        U ordinal=f.word(raw(ordinals+2*i));
        CHECK(ordinal<read(exports+20));
        U target=read(functions+4*ordinal);
        CHECK(target);
        if(executable(target))++methods;
    }
    CHECK(methods==520);
    U root=raw(f.read(opt+112));
    auto child=[&](U dir,U id,bool nested){
        U count=f.word(dir+12)+f.word(dir+14);
        for(U i=0;i<count;++i){
            U p=dir+16+i*8;
            if(f.read(p)!=id)continue;
            U target=f.read(p+4);
            CHECK(bool(target>>31)==nested);
            return root+(target&0x7fffffff);
        }
        throw runtime_error("Missing manifest resource");
    };
    U manifest=child(child(root,24,true),1,true);
    CHECK(f.word(manifest+12)==0 && f.word(manifest+14)==1);
    U entry=child(manifest,f.read(manifest+16),false);
    auto xml=f.str(raw(f.read(entry)),f.read(entry+4));
    for(auto token:{">PerMonitorV2,PerMonitor</dpiAwareness>","{8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a}",
                    "requestedExecutionLevel level=\"asInvoker\"",">true</dpiAware>"})
        CHECK(xml.find(token)!=string::npos);
    U end=0;
    for(auto& s:image.sections){
        CHECK(s.va>=end && (s.flags&0xa0000000)!=0xa0000000);
        end=s.va+s.length;
    }
    const set<string> allowed={"kernel32.dll","user32.dll","gdi32.dll","advapi32.dll","winmm.dll","ole32.dll","d3d11.dll"};
    set<string> seen;
    for(U p=raw(f.read(opt+104));f.read(p+12);p+=20){
        auto dll=lower(f.str(raw(f.read(p+12))));
        require(allowed.count(dll)!=0,"Unexpected import "+dll);
        seen.insert(dll);
        for(U q=raw(f.read(p));f.read(q);q+=4){
            if(f.read(q)>>31)continue;
            auto name=lower(f.str(raw(f.read(q))+2));
            CHECK(!name.starts_with("mci") && !name.starts_with("waveout"));
        }
    }
    CHECK(seen.count("kernel32.dll") && seen.count("user32.dll") && seen.count("d3d11.dll"));
    cout<<"Verified linked exports, manifest, imports and memory protections.\n";
}
