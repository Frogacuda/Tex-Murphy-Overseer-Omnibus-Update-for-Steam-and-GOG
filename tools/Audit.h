// Reject old media dependencies, unsafe section flags and stale game entry points.
void audit(fs::path file){
    Image image(load(file));
    auto& f=image.file;
    U opt=image.opt;
    auto raw=[&](U rva){return image.raw(rva);};
    auto read=[&](U rva){return f.read(raw(rva));};
    auto withinRuntime=[&](U va){
        for(auto& s:image.sections)
            if(s.name==".runtime" && (s.flags&IMAGE_SCN_MEM_EXECUTE) && va>=s.va && va-s.va<s.length)return true;
        return false;
    };
    auto branch=[&](U site,Byte opcode){
        CHECK(f.at(raw(site))==opcode);
        return site+5+read(site+1);
    };
    auto expect=[&](U va,string hex){
        auto b=unhex(hex);CHECK(f.slice(raw(va),U(b.size()))==b);
    };
    CHECK(withinRuntime(f.read(opt+16)));
    {
        // Test the staged image, including the entry jumps used by the VC4
        // frame records and the slots reached only through vtables.
        auto service=[&](U va){CHECK(withinRuntime(branch(va-base,0xe9)));};
#define CRT_ENTRY(name, va, symbol) service(va);
#include "../steam/game/runtime-entries.inc"
#undef CRT_ENTRY
#define STATIC_SERVICE(va, symbol) service(va);
#define GAME_SERVICE(va, name) service(va);
#include "../steam/game/runtime-services.inc"
#undef GAME_SERVICE
#undef STATIC_SERVICE
        for(U va:{0x51b2d0,0x51d370,0x51fe40,0x521d20,0x522370,0x527560})
            CHECK(f.at(raw(va-base))==0xcc);
    }
    CHECK((f.word(opt+70)&0x140)==0x140);
    CHECK(f.get<float>(raw(0x12f3dc))==0.00001f);
    CHECK(f.get<float>(raw(0x12f3d8))==float(0.6f+0.00001));
    CHECK(withinRuntime(read(0x12e338)-base));
    CHECK(!read(0x15c4e4));
    for(auto range:{pair<U,U>{0xbc475,0xbdfa6}, {0xbdfb0,0xbdff7},
                    {0xba6b7,0xba732}, {0xbe790,0xbeaae}, {0x15e94c,0x15e98c}})
        for(U site=range.first;site<range.second;++site) CHECK(!f.at(raw(site)));
    for(U site:{0x8d1d0,0xa3d76,0xa3fe0,0x437af,0x9aad8,0x9ac17,0x9ad95,0x9b076,0x9c519,0x9cc9a,
                0xf8614,0x11086f,0x1113d7,0x11050a,0x11245a,0x1124d2,0x11366b,0x1138f1,
                0x7add,0x7d73,0x14dd1,0x5f479,0x91138,0x91a41,0x9ba40,
                0xc7a2b,0xcab88,0xd398f,0xd4eb4,0x3ff49,0x313a0,0x2b069,0x62d58,0x631d5}){
        expect(site,"ff25");
        U slot=read(site+2)-base;
        CHECK(slot>=extra && slot<runtimeStart && withinRuntime(read(slot)-base));
    }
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
    U entry=child(child(child(root,24,true),1,true),0,false);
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
            if(f.read(p+16)<0x200000)CHECK(name!="cocreateinstance");
        }
    }
    CHECK(allowed==seen);
    for(U v=0x12f248;v<0x12f2c0;v+=4) CHECK(!read(v));
    for(U v=0x12f2c0;v<0x12f338;v+=4) CHECK(read(v)>=0x401000);
    for(U va:{0x4ad44c,0x4ad512,0x4e7c5e,0x5012b1,0x502fb4,0x5031b7,0x5038e0,0x436065,0x4371e7,0x496950,0x513d74,0x513e33,0x513fdf}){
        expect(va-base,"ff25");
        CHECK(withinRuntime(read(read(va-base+2)-base)-base));
    }
    cout<<"Verified game entry points, manifest, imports and memory protections.\n";
}
