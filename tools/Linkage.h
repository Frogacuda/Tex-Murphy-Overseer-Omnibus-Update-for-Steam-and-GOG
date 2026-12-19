// Expose the game data and service addresses as ordinary COFF symbols.
// Only ABI entries need stable addresses. LINK places all C++ bodies,
// binds calls, emits absolute relocations and records debug locations.
struct GameLinkage {
    map<U,string> entries;
    map<string,U> globals;
    map<string,string> services;
    GameLinkage(fs::path dir) {
        auto loadNames=[&](const char* file, auto insert) {
            auto table=JsonObject::Parse(json(dir/file));
            for(auto item:table)
                insert(winrt::to_string(item.Key()),winrt::to_string(item.Value().GetString()));
        };
        loadNames("methods.json",[&](string va,string name) {
            CHECK(!name.empty() && entries.emplace(number(va),name).second);
        });
        loadNames("services.json",[&](string name,string target) {
            CHECK(services.emplace(name,target).second);
        });
#define CLEANUP(Type, target) CHECK(services.emplace("?destroy@" #Type "@@QAEXXZ",target).second);
#include "../steam/game/cleanup.inc"
#undef CLEANUP
        loadNames("globals.json",[&](string name,string va) {
            CHECK(globals.emplace(name,number(va)).second);
        });
        U end=base+0x1000;
        for(auto& [va,name]:entries) {
            CHECK(va>=end && va<=base+0x12a000-5);
            end=va+5;
        }
        for(auto& [name,target]:services) {
            auto valid=[](const string& s){
                return !s.empty() && s.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_?@$")==string::npos;
            };
            CHECK(valid(name) && valid(target) && !services.count(target) && !globals.count(name));
        }
        for(auto& [name,va]:globals)
            CHECK(entries.count(va) || (va>=base+0x12a000 && va<base+0x19b000));
    }
};

void reserveGameSections(){
    GameLinkage api("../../steam/layout");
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
    vector<IMAGE_SYMBOL> table;
    map<string,U> indices;
    Buffer strings(4);
    auto symbol=[&](const string& name,U address) {
        IMAGE_SYMBOL record{};
        record.StorageClass=IMAGE_SYM_CLASS_EXTERNAL;
        if(address) {
            U rva=address-base;
            auto i=upper_bound(starts.begin(),starts.end(),rva)-starts.begin();
            CHECK(i>0 && i<=header.NumberOfSections);
            record.SectionNumber=SHORT(i);
            record.Value=rva-starts[i-1];
        }
        if(name.size()<=8) memcpy(record.N.ShortName,name.data(),name.size());
        else {
            record.N.Name.Long=U(strings.size());
            strings.insert(strings.end(),name.begin(),name.end());
            strings.push_back(0);
        }
        CHECK(indices.emplace(name,U(table.size())).second);
        table.push_back(record);
    };
    for(auto &[name,va]:api.globals)symbol(name,va);
    // Resolve differently named declarations against their C++ definitions.
    // No intermediate game address is involved in these calls.
    ostringstream aliases;
    for(auto &[name,target]:api.services)
        aliases<<"/alternatename:"<<name<<"="<<target<<'\n';
    save("services.rsp",aliases.str());
    vector<IMAGE_RELOCATION> refs;
    for(auto &[va,name]:api.entries){
        CHECK(!api.services.count(name) && !api.globals.count(name));
        if(!indices.count(name))symbol(name,0);
        U site=va-base-starts.front();
        obj.at(offset+site)=0xe9;
        IMAGE_RELOCATION ref{};
        ref.VirtualAddress=site+1;
        ref.SymbolTableIndex=indices.at(name);
        ref.Type=IMAGE_REL_I386_REL32;
        refs.push_back(ref);
    }
    for(U i=0;i<header.NumberOfSections;++i){
        CHECK(starts[i]<starts[i+1] && starts[i]%4096==0);
        IMAGE_SECTION_HEADER section{};
        string name=".slot"+to_string(i);
        memcpy(section.Name,name.data(),name.size());
        section.Characteristics=IMAGE_SCN_CNT_CODE|IMAGE_SCN_MEM_READ|
                                IMAGE_SCN_MEM_EXECUTE|IMAGE_SCN_ALIGN_16BYTES;
        section.SizeOfRawData=starts[i+1]-starts[i];
        section.PointerToRawData=offset+starts[i]-starts.front();
        if(i==0){
            CHECK(refs.size()<65535);
            section.PointerToRelocations=U(obj.size());
            section.NumberOfRelocations=H(refs.size());
        }
        obj.put(sizeof(header)+i*sizeof(section),section);
    }
    auto append=[&](const auto& items){
        auto bytes=reinterpret_cast<const Byte*>(items.data());
        obj.insert(obj.end(),bytes,bytes+items.size()*sizeof(items[0]));
    };
    append(refs);
    header.PointerToSymbolTable=U(obj.size());
    header.NumberOfSymbols=U(table.size());
    obj.put(0,header);
    append(table);
    strings.set(0,U(strings.size()));
    append(strings);
    obj.write("reserve.obj");
    cout<<"Prepared "<<refs.size()<<" game entries for MSVC LINK.\n";
}
