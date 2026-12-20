#pragma once

// Compile packed game records into ordinary read-only and writable data.
// Fields may be unaligned or share storage with a named record. COFF lets
// LINK resolve them without C++ packing assumptions or startup fixups.
void compileTables(fs::path dir)
{
    struct Block {
        Buffer bytes;
        vector<IMAGE_RELOCATION> refs;
    };
    Block constants{load(dir/"constants.bin")}, state{load(dir/"globals.bin")};
    state.bytes.resize(0x60000);
    vector<IMAGE_SYMBOL> symbols;
    map<string,U> indices;
    Buffer strings(4);
    auto symbol=[&](const string& name,SHORT section=0,U offset=0){
        auto [it,inserted]=indices.emplace(name,U(symbols.size()));
        if(!inserted){
            require(!section,"Duplicate record "+name);
            return it->second;
        }
        IMAGE_SYMBOL s{};
        s.StorageClass=IMAGE_SYM_CLASS_EXTERNAL;
        s.SectionNumber=section;
        s.Value=offset;
        if(name.size()<=8) memcpy(s.N.ShortName,name.data(),name.size());
        else {
            s.N.Name.Long=U(strings.size());
            strings.insert(strings.end(),name.begin(),name.end());
            strings.push_back(0);
        }
        symbols.push_back(s);
        return it->second;
    };
    // This object contains no executable code or exception handlers.
    symbol("@feat.00",IMAGE_SYM_ABSOLUTE,1);
    symbols.back().StorageClass=IMAGE_SYM_CLASS_STATIC;
    symbol("_gameConstants",1);
    symbol("_gameState",2);
    auto block=[&](string name)->Block& {
        if(name=="_gameConstants")return constants;
        require(name=="_gameState","Unknown record group "+name);
        return state;
    };
    auto rows=[&](const char* file,auto handle){
        istringstream input(readText(dir/file));
        string line;
        while(getline(input,line)){
            istringstream row(line);
            handle(row);
            string extra;
            require(row && !(row>>extra),"Malformed row in "+string(file)+": "+line);
        }
    };
    rows("records.txt",[&](istream& row){
        string group,pos,name;
        row>>group>>pos>>name;
        auto& b=block(group);
        U offset=number(pos);
        CHECK(offset<b.bytes.size());
        symbol(name,&b==&constants?1:2,offset);
    });
    auto reference=[&](Block& b,U pos,string target,U addend){
        CHECK(b.bytes.read(pos)==0);
        if(!b.refs.empty())CHECK(pos>=b.refs.back().VirtualAddress+4);
        if(addend)CHECK(addend<block(target).bytes.size());
        b.bytes.set(pos,addend);
        IMAGE_RELOCATION field{};
        field.VirtualAddress=pos;
        field.SymbolTableIndex=symbol(target);
        field.Type=IMAGE_REL_I386_DIR32;
        b.refs.push_back(field);
    };
    rows("fields.txt",[&](istream& row){
        string group,pos,target,delta;
        row>>group>>pos>>target>>delta;
        reference(block(group),number(pos),target,number(delta));
    });

    // Script and adapter IDs identify callbacks, never executable locations.
    auto& table=constants.bytes;
    U start=alignUp(U(table.size()),8), previous=0;
    table.resize(start);
    symbol("_gameCallbacks",1,start);
    rows("callbacks.txt",[&](istream& row){
        string key,target;
        row>>key>>target;
        U id=number(key), pos=U(table.size());
        CHECK(id>previous && id<0x52a000);
        previous=id;
        table.resize(pos+8);
        table.set(pos,id);
        reference(constants,pos+4,target,0);
    });
    U end=U(table.size());
    symbol("_gameCallbackCount",1,end);
    table.resize(end+4);
    table.set(end,(end-start)/8);

    IMAGE_FILE_HEADER header{};
    header.Machine=IMAGE_FILE_MACHINE_I386;
    header.NumberOfSections=2;
    Buffer obj(sizeof(header)+2*sizeof(IMAGE_SECTION_HEADER));
    auto append=[&](const auto& items){
        if(items.empty())return;
        auto bytes=reinterpret_cast<const Byte*>(items.data());
        obj.insert(obj.end(),bytes,bytes+items.size()*sizeof(items[0]));
    };
    auto emit=[&](Block& b,unsigned index,const char* name,U flags){
        IMAGE_SECTION_HEADER section{};
        memcpy(section.Name,name,strlen(name));
        section.Characteristics=IMAGE_SCN_CNT_INITIALIZED_DATA|IMAGE_SCN_MEM_READ|
                                IMAGE_SCN_ALIGN_16BYTES|flags;
        section.SizeOfRawData=U(b.bytes.size());
        section.PointerToRawData=U(obj.size());
        append(b.bytes);
        CHECK(b.refs.size()<65535);
        section.PointerToRelocations=U(obj.size());
        section.NumberOfRelocations=H(b.refs.size());
        append(b.refs);
        obj.put(sizeof(header)+index*sizeof(section),section);
    };
    emit(constants,0,".rdata",0);
    emit(state,1,".data",IMAGE_SCN_MEM_WRITE);
    header.PointerToSymbolTable=U(obj.size());
    header.NumberOfSymbols=U(symbols.size());
    obj.put(0,header);
    append(symbols);
    strings.set(0,U(strings.size()));
    append(strings);
    obj.write("tables.obj");
}
