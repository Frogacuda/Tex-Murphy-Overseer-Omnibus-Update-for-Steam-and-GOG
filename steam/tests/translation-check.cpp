#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include "../diagnostics.h"
#include <algorithm>
#include <string>
#include <cassert>
#include "../translation.inl"
#include "../render/media/localized-captions.h"

// Independent stored ZIP fixture from Python zipfile, no game files required.
static void checkPack() {
    unsigned char data[]={
        80,75,3,4,20,0,0,0,0,0,0,0,33,0,241,247,
        35,159,12,0,0,0,12,0,0,0,8,0,0,0,116,101,
        120,116,46,116,115,118,83,84,82,45,49,9,72,97,108,108,
        111,10,80,75,3,4,20,0,0,0,0,0,0,0,33,0,
        12,126,127,216,4,0,0,0,4,0,0,0,9,0,0,0,
        97,114,116,47,88,46,98,109,112,116,101,115,116,80,75,1,
        2,20,0,20,0,0,0,0,0,0,0,33,0,241,247,35,
        159,12,0,0,0,12,0,0,0,8,0,0,0,0,0,0,
        0,0,0,0,0,128,1,0,0,0,0,116,101,120,116,46,
        116,115,118,80,75,1,2,20,0,20,0,0,0,0,0,0,
        0,33,0,12,126,127,216,4,0,0,0,4,0,0,0,9,
        0,0,0,0,0,0,0,0,0,0,0,128,1,50,0,0,
        0,97,114,116,47,88,46,98,109,112,80,75,5,6,0,0,
        0,0,2,0,2,0,109,0,0,0,93,0,0,0,19,0,
        79,118,101,114,115,101,101,114,45,108,97,110,103,45,118,49,
        58,100,101,
    };
    char path[MAX_PATH]{};
    assert(GetTempFileNameA(".","lng",0,path));
    auto save=[&](size_t n) {
        FILE *out=fopen(path,"wb");
        assert(out && fwrite(data,1,n,out)==n);
        fclose(out);
    };
    languageArchive::Archive archive;
    std::vector<unsigned char> bytes;
    save(sizeof data);
    {
        translation::File file(path);
        assert(!archive.open(file.fp,"fr"));
        assert(archive.open(file.fp,"de"));
        assert(!archive.load(file.fp,"missing",bytes));
        assert(archive.load(file.fp,"text.tsv",bytes) && bytes.size()==12);
        assert(archive.load(file.fp,"art/X.bmp",bytes) && bytes.size()==4);
    }
    data[archive.entries.at("art/X.bmp").offset]^=1;
    save(sizeof data);
    {
        translation::File file(path);
        assert(archive.open(file.fp,"de"));
        assert(!archive.load(file.fp,"art/X.bmp",bytes));
        assert(archive.load(file.fp,"text.tsv",bytes));
    }
    save(sizeof data-1);
    {
        translation::File file(path);
        assert(!archive.open(file.fp,"de") && archive.entries.empty());
    }
    assert(std::remove(path)==0);
}

int main() {
    checkPack();
    using namespace translation;
    select(pack,"/F -foo \"folder -g \"");
    assert(!active());
    select(pack,"-f"); assert(track()==1);
    select(pack,"\"-G\""); assert(track()==2);
    select(pack,"-i"); assert(active() && track()==0 && Text(pack.code)=="it");
    select(pack,"-s");
    assert(active() && track()==0 && Text(pack.code)=="es");
    parse(pack,"\xef\xbb\xbfSTR-1\tNi\xc3\xb1o\r\nSTR-2\t  \nSTR-3\t%s\nSTR-4\t\xff\n"
               "STR-540\tPEZ\nSTR-510\tABC\nSTR-620\tLUNA\nSTR-500\tSOL\nSTR-640\tDOS Y DOS\n"
               "STR-9001\tUno\\rDos\nC01-0002\tSol\nC01-0004\t^2\nC01.000-EN-003\tHola\n"
               "DLG-1-title\tUno\nOV-1024-4\tDos\n");
    parse(pack,"HELP-20-title\tHilfe\nHELP-20-body\t\\\\*|Titel\\nText\nHELP-30-body\tbad\n");
    assert(Text(help(20,true))=="Hilfe" && Text(help(20,false))=="\\*|Titel\nText");
    parse(pack,"HELP-632-body\t\\nText\n");
    assert(Text(help(632,false))=="\nText");
    assert(!help(30,false) && !help(31,true));
    char buf[256]="Open";
    resource(1,buf,4); assert(Text(buf)=="Open");
    resource(1,buf,256); assert(Text(buf)=="Ni\xf1o");
    for (int i : {2,3,4,5,540}) {
        resource(i,buf,256); assert(Text(buf)=="Ni\xf1o");
    }
    for (const char *bad : {"Missing", "%s %s", "%n", "%20s", "%s^", "%s%%"}) {
        pack.entries["STR-16017"]=bad;
        strcpy_s(buf,"Going to %s...");
        resource(16017,buf,128);
        assert(Text(buf)=="Going to %s...");
    }
    pack.entries["STR-16017"]="Yendo a %s...";
    pack.entries["STR-16018"]="Volviendo a %s...";
    resource(16017,buf,128); assert(Text(buf)=="Yendo a %s...");
    resource(16018,buf,128); assert(Text(buf)=="Volviendo a %s...");
    strcpy_s(buf,"Report");
    resource(9001,buf,256); assert(Text(buf)=="Uno\rDos");
    const auto english = fax::split("2. Subject:  Sylvia Linsky~ Info:  b. 2011");
    assert(english.subject=="Subject:  Sylvia Linsky" && english.heading=="Info:" && english.body=="b. 2011");
    parse(pack,"STR-9002\t2. Asunto: Sylvia Linsky~ Informaci\xc3\xb3n:  n. 2011: Eureka\n"
               "STR-9003\t3. Asunto: Larry~ Datos:   \n");
    strcpy_s(buf,"2. Subject: Sylvia Linsky~ Info: b. 2011");
    resource(9002,buf,256);
    auto spanish = fax::split(buf);
    assert(spanish.subject=="Asunto: Sylvia Linsky" && spanish.heading=="Informaci\xf3n:" &&
           spanish.body=="n. 2011: Eureka");
    strcpy_s(buf,"3. Subject: Larry~ Info: Original");
    resource(9003,buf,256);
    assert(fax::split(buf).body=="Original");
    auto french = fax::split("12. Nom du sujet : A~ Plus de renseignements : B");
    assert(french.subject=="Nom du sujet : A" && french.heading=="Plus de renseignements :" && french.body=="B");
    assert(fax::split("Subject~No heading").body=="No heading");
    dialog(1,-1,buf); assert(Text(buf)=="Uno");
    parse(pack,"OV-1026-4\tBrillo\nUI-Modern\tModerno\nUI-HelpControls\tUse el teclado.\nUI-Bad\t%s\n");
    strcpy_s(buf,"Directory");
    dialog(1032,1,buf); assert(Text(buf)=="Directory");
    parse(pack,"DLG-1032-0\tAyuda (F1)\nDLG-1032-1\tDirectorio\nDLG-1032-2\tAceptar\n");
    dialog(1032,0,buf); assert(Text(buf)=="Ayuda (F1)");
    dialog(1032,1,buf); assert(Text(buf)=="Directorio");
    dialog(1032,2,buf); assert(Text(buf)=="Aceptar");
    dialog(1026,4,buf); assert(Text(buf)=="Brillo");
    assert(Text(ui("UI-Modern","Modern",24))=="Moderno");
    assert(Text(ui("UI-Modern","Modern",5))=="Modern");
    assert(Text(ui("UI-Bad","Safe",48))=="Safe");
    assert(Text(ui("UI-Missing","Fallback",48))=="Fallback");
    assert(Text(ui("UI-HelpControls","Help",480))=="Use el teclado.");
    dialog(1024,4,buf); assert(Text(buf)=="Dos");
    assert(answer(540,"Fish","fish") && answer(540,"Fish","pez"));
    assert(answer(620,"Moon","Luna") && !answer(510,"NEXUS","ABC"));
    assert(answer(500,nullptr,"SOL      ") && !answer(500,nullptr,"SOL A"));
    assert(answer(640,nullptr,"dos y dos") && !answer(641,nullptr,"dos y dos"));
    const unsigned char bytes[]="xxabcd";
    const char *str=reinterpret_cast<const char *>(bytes)+2;
    script("c01.dat");
    assert(Text(line(bytes,str,80))=="Sol" && line(bytes,str,2)==str);
    assert(line(bytes,str+2,80)==str+2);
    script("r01.dat"); assert(line(bytes,str,80)==str);
    using namespace localizedCaptions;
    Byte header[20]{};
    std::vector<Cue> en{{header,"One",1},{header,"Two",2},{header,"Three",3}};
    std::vector<Cue> fr{{header," ",1},{header,"Trois",3},{header,"Plus",4}};
    int n=0;
    auto data=merge(en,fr,[](unsigned i){return cue("data\\c01.000",i);},n);
    auto result=unpack(data.data(),n);
    assert(n==4 && Text(result[0].text)=="One" && Text(result[1].text)=="Two");
    assert(Text(result[2].text)=="Hola" && Text(result[3].text)=="Plus");
    assert(word(result[1].record+16)==1);
    puts("Language selection, fallbacks, puzzle answers and cue matching passed");
}
