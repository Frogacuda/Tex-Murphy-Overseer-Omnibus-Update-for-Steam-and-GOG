// Read COFF using the Windows SDK definitions. All game objects are i386.
struct Coff {
    Buffer bytes;
    IMAGE_FILE_HEADER header;
    explicit Coff(fs::path path): bytes(load(path)),header(bytes.get<IMAGE_FILE_HEADER>(0)){
        CHECK(header.Machine==IMAGE_FILE_MACHINE_I386 && header.NumberOfSections);
    }
    IMAGE_SECTION_HEADER section(int n) const {
        CHECK(n>0 && n<=header.NumberOfSections);
        return bytes.get<IMAGE_SECTION_HEADER>(20+header.SizeOfOptionalHeader+(n-1)*40);
    }
    string symbolName(U p) const {
        return bytes.read(p) ? bytes.str(p,8) :
            bytes.str(header.PointerToSymbolTable + header.NumberOfSymbols*18 + bytes.read(p+4));
    }
    // Calls bind relative to the next instruction. Data operands carry an
    // absolute address and must also be recorded in the PE relocation table.
    struct Operand { string name; bool absolute; };
    map<U,Operand> operands(const IMAGE_SECTION_HEADER& section) const {
        map<U,Operand> result;
        for(U i=0;i<section.NumberOfRelocations;++i){
            auto fix=bytes.get<IMAGE_RELOCATION>(section.PointerToRelocations+i*sizeof(IMAGE_RELOCATION));
            bool absolute=fix.Type==IMAGE_REL_I386_DIR32;
            CHECK((absolute || fix.Type==IMAGE_REL_I386_REL32) && fix.SymbolTableIndex<header.NumberOfSymbols);
            U p=header.PointerToSymbolTable+18*fix.SymbolTableIndex;
            auto symbol=bytes.get<IMAGE_SYMBOL>(p);
            CHECK(symbol.StorageClass==IMAGE_SYM_CLASS_EXTERNAL);
            CHECK(!symbol.Value);
            CHECK(section.SizeOfRawData>=5 && fix.VirtualAddress && fix.VirtualAddress<=section.SizeOfRawData-4);
            U site=section.PointerToRawData+fix.VirtualAddress;
            if(!absolute){
                Byte op=bytes.at(site-1);
                bool conditional=fix.VirtualAddress>=2 && bytes.at(site-2)==0x0f && (op&0xf0)==0x80;
                CHECK((op==0xe8 || op==0xe9 || conditional) && !bytes.read(site));
            }
            CHECK(result.emplace(fix.VirtualAddress,Operand{symbolName(p),absolute}).second);
        }
        return result;
    }
    template<class F> void symbols(F visit)const{
        U count=header.NumberOfSymbols,table=header.PointerToSymbolTable;
        bytes.bounds(table,size_t(count)*18);
        for(U i=0;i<count;){
            U p=table+i*18;
            auto s=bytes.get<IMAGE_SYMBOL>(p);
            visit(symbolName(p),s);
            i+=1+s.NumberOfAuxSymbols;
        }
    }
};
// Fixed addresses are part of the x86 ABI used by the host and game data.
// Start with empty storage. Only current source files contribute code.
void assemble(){
    constexpr U start=0x401000;
    Buffer code(0x529fc2-start),used(code.size());
    auto reserve=[&](U va,U length){
        CHECK(length);
        code.bounds(va-start,length);
        for(U i=0;i<length;++i){
            auto &byte=used[va-start+i];
            require(!byte,"Overlapping code at "+to_string(va));
            byte=1;
        }
    };
    auto methods=JsonArray::Parse(json("../../steam/layout/methods.json"));
    map<U,string> implementations;
    map<string,U> functions,shared;
    map<U,map<string,U>> bindings,globals;
    set<U> newSites,callTargets;
    auto bindData=[&](U va,const string& name,U offset){
        U address=globals.at(va).at(name);
        if (!offset && ((va==0x450ff2 && address==0x45100f && name=="_exitSequenceAddress") ||
                        (va==0x45c5d6 && address==0x45c5f3 && name=="_exitClipAddress") ||
                        (va==0x490f24 && address==0x490f41 && name=="_exitPlayerAddress"))) {
            CHECK(implementations.count(address));
            return address;
        }
        // Bind only verified IAT entries with no pointer arithmetic.
        if (name=="_archiveSeek" || name=="_archiveRead" || name=="_archiveWrite" ||
            name=="_createRasterLock" || name=="_deleteRasterLock") {
            CHECK(!offset);
            if (name=="_archiveSeek") CHECK(address==0x5996a4 && (va==0x49f57a || va==0x49f694 || va==0x49f6d4));
            if (name=="_archiveRead") CHECK(address==0x5996b0 && (va==0x49f269 || va==0x4a1040));
            if (name=="_archiveWrite") CHECK(address==0x5995dc && va==0x49f2c9);
            if (name=="_createRasterLock") CHECK(address==0x599734 && va==0x4a15d6);
            if (name=="_deleteRasterLock") CHECK(address==0x599730 && va==0x4a1630);
            return address;
        }
        if (name=="_lockState" || name=="_unlockState") {
            CHECK(!offset && (va==0x4a3b7a || va==0x4a3be8));
            CHECK(address==(name=="_lockState" ? 0x599724 : 0x599728));
            return address;
        }
        if (name=="_findDialog" || name=="_loadDialog" || name=="_lockDialog") {
            CHECK(!offset && (va==0x4d9a84 || va==0x4da8c5));
            CHECK(address==(name=="_findDialog" ? 0x59970c : name=="_loadDialog" ? 0x599710 : 0x5996e8));
            return address;
        }
        if (!offset && (
            (va==0x490f8a && name=="_eraseSave" && address==0x5995e8) ||
            (va==0x423950 && name=="_allocateSegment" && address==0x599694) ||
            (va==0x423950 && name=="_lockSegment" && address==0x599698) ||
            (va==0x42ab6f && name=="_peekInput" && address==0x599794) ||
            (va==0x42ab6f && name=="_getQueued" && address==0x599790) ||
            (va==0x42ab6f && name=="_translateQueued" && address==0x59978c) ||
            (va==0x42ab6f && name=="_dispatchQueued" && address==0x599788) ||
            (va==0x4cd674 && name=="_delayButton" && address==0x5996bc) ||
            (va==0x4d9560 && name=="_loadModule" && address==0x599718) ||
            (va==0x4d986a && name=="_loadString" && address==0x599814) ||
            (va==0x4da8c5 && name=="_resourceSize" && address==0x599708) ||
            (va==0x4d4d5a && name=="_systemMetric" && address==0x599778) ||
            (va==0x4d4d5a && name=="_keyState" && address==0x599774) ||
            (va==0x42aad3 && name=="_inputTicks" && address==0x599840)))
            return address;
        if (va==0x42a94e || va==0x42a9b7 || va==0x42aa45 || va==0x42aad3) {
            CHECK(!offset);
            CHECK((name=="_peekInput" && address==0x599794) ||
                  (name=="_getQueued" && address==0x599790) ||
                  (name=="_translateQueued" && address==0x59978c) ||
                  (name=="_dispatchQueued" && address==0x599788));
            return address;
        }
        if(name=="_peekInput"){
            CHECK(address==0x599794 && !offset &&
                  (va==0x42a7f0 || va==0x42a82a || va==0x42a864 || va==0x42a89e));
            return address;
        }
        CHECK(address>=0x52a000 && address<0x599000 && offset<0x599000-address);
        return address+offset;
    };
    set<U> localRuntime{
#define LOCAL_SERVICE(va, name) va,
#include "../steam/game/runtime-local.inc"
#undef LOCAL_SERVICE
    };
    for(auto item:methods){
        auto row=item.GetObject();
        U va=number(text(row,L"va"));
        if(va>=0x5182d8 && va<0x5277c0) CHECK(localRuntime.erase(va)==1);
        // Multiple slots may share one implementation. Calls to those need an explicit target.
        auto [it,unique]=functions.emplace(text(row,L"symbol"),va);
        if(!unique)it->second=0;
        CHECK(implementations.emplace(va,text(row,L"symbol")).second);
        if(row.HasKey(L"data")){
            for(auto entry:row.GetNamedObject(L"data")){
                auto name=winrt::to_string(entry.Key());
                U address=number(winrt::to_string(entry.Value().GetString()));
                auto [it,added]=shared.emplace(name,address);
                CHECK(added || it->second==address);
                globals[va].emplace(name,address);
            }
        }
        if(row.HasKey(L"calls")){
            for(auto binding:row.GetNamedObject(L"calls")){
                U target=number(winrt::to_string(binding.Value().GetString()));
                bindings[va].emplace(winrt::to_string(binding.Key()),target);
            }
        }
    }
    CHECK(localRuntime.empty());

    // Dialogs, views and pixel surfaces are linked to host implementations.
    set<U> host;
#define DIALOG(name, va, bytes, flag, mode, ctor, run, dtor) host.insert(va);
#include "../steam/ui/dialogs.inc"
#undef DIALOG
#define FINISH(name, va, table, base) host.insert(va);
#include "../steam/ui/finish-views.inc"
#undef FINISH
#define SURFACE(bits, vt, blank, buffer, rows, wrap, create, createRows) host.insert({blank,buffer,rows,wrap,create,createRows});
#include "../steam/ui/surfaces.inc"
#undef SURFACE
    // Compiler versions can produce different instruction lengths. Keep
    // the ABI entry fixed and use the former software raster region for
    // bodies that need more room. No absolute pointers target this region.
    U nextBody=methodBank;
    Coff obj("methods.obj");
    map<string,int> symbols;
    obj.symbols([&](string name,auto s){
        if(s.StorageClass==IMAGE_SYM_CLASS_EXTERNAL && s.SectionNumber>0 &&
           (obj.section(s.SectionNumber).Characteristics&IMAGE_SCN_CNT_CODE)){
            CHECK(!s.Value && symbols.emplace(name,s.SectionNumber).second);
        }
    });

    for(auto item:methods){
        auto row=item.GetObject();
        U va=number(text(row,L"va")),capacity=value(row,L"size");
        const auto& name=implementations.at(va);
        reserve(va,capacity);
        fill_n(code.begin()+(va-start),capacity,0xcc);
        if(host.erase(va)){
            CHECK(capacity>=5 && !symbols.count(name));
            continue;
        }
        require(symbols.count(name)!=0,"Missing "+name);
        auto section=obj.section(symbols.at(name));
        require(section.SizeOfRawData!=0,"Empty game method "+name);
        U location=va;
        if(section.SizeOfRawData>capacity){
            require(capacity>=5 && section.SizeOfRawData<=methodBankEnd-nextBody,
                    "No space for "+name+" ("+to_string(section.SizeOfRawData)+" bytes)");
            location=nextBody;
            reserve(location,section.SizeOfRawData);
            nextBody=alignUp(location+section.SizeOfRawData,16);
            code.at(va-start)=0xe9;
            code.set(va-start+1,location-(va+5));
            callTargets.insert(location);
            cout<<"Extended method "<<name<<" to "<<section.SizeOfRawData<<" bytes."<<endl;
        }
        auto body=obj.bytes.slice(section.PointerToRawData,section.SizeOfRawData);
        for(auto& [site,operand]:obj.operands(section)){
            const auto& symbol=operand.name;
            if(operand.absolute){
                U target=bindData(va,symbol,body.read(site));
                CHECK(newSites.insert(location+site).second);
                body.set(site,target);
            }else{
                const auto& calls=bindings[va];
                require(calls.count(symbol)||functions.count(symbol),"Unresolved call from "+name+" to "+symbol);
                U target=calls.count(symbol)?calls.at(symbol):functions.at(symbol);
                CHECK(target>=start && target-start<code.size());
                callTargets.insert(target);
                body.set(site,target-(location+site+4));
            }
        }
        code.copyAt(location-start,body);
    }
    CHECK(host.empty());
    ostringstream sites;
    sites<<digest(code.data(),code.size())<<'\n';
    for(U target:callTargets)sites<<"call "<<target<<'\n';
    for(U p:newSites)sites<<"data "<<p<<'\n';
    save("game.fixups",sites.str());
    code.write("game.text");
    cout<<"Placed "<<methods.Size()<<" C++ and host entries.\n";
}
