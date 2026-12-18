#include "../../audio/sqsh.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <filesystem>

using namespace sqsh;
static unsigned blocks=0,files=0;
static unsigned get(const Byte* src)
{
    unsigned n;
    std::memcpy(&n,src,4);
    return n;
}
static bool checkPacket(const Byte* data,unsigned size)
{
    static Byte guard[pcmBytes+16],modern[pcmBytes+16];
    std::memset(guard,0x55,sizeof guard);
    std::memset(modern,0x55,sizeof modern);
    unsigned actual=decode(data,size,modern+8,pcmBytes);
    if (!actual) {
        std::printf("Rejected packet of %u bytes, format %x\n",size,data[0]);
        return false;
    }
    if (actual>pcmBytes || std::memcmp(modern,guard,8) ||
        std::memcmp(modern+8+actual,guard+8+actual,pcmBytes+8-actual)) return false;
    ++blocks;
    return true;
}

static unsigned bankClips=0, damaged=0;
static bool bank(const std::filesystem::path& path)
{
    auto size=std::filesystem::file_size(path);
    if (size>64000000) return false;
    std::vector<Byte> data(size+4), pcm(pcmBytes);
    auto* file=_wfopen(path.c_str(),L"rb");
    if (!file) return false;
    bool ok=std::fread(data.data(),1,size,file)==size;
    std::fclose(file);
    if (!ok) return false;
    for (unsigned h=0;h+44<=size;++h) {
        if (std::memcmp(data.data()+h,"SQSH",4)) continue;
        unsigned bytes=get(data.data()+h+4);
        if (bytes<36 || bytes>size-h-8) return false;
        unsigned end=h+8+bytes;
        ++bankClips;
        for (unsigned i=h+44;i<end;) {
            unsigned used;
            auto* src=data.data()+i;
            unsigned n=packet(src,end-i,pcm.data(),used);
            // R31 contains a texture directory in the second packet.
            if (i==214160 && end>217112 && !std::memcmp(data.data()+217100,"Floor NE.gif",12)) {
                ++damaged;
                break;
            }
            if (!n || !checkPacket(src+4,used-4)) {
                std::printf("Bank %s offset %u\n",path.filename().string().c_str(),i);
                return false;
            }
            i+=used;
        }
        h=end-1;
    }
    return true;
}

// Only run the legacy decoder against trusted game data.
static bool room(const std::filesystem::path& path)
{
    std::vector<Byte> data(8192+4), decoded(pcmBytes);
    for (auto& item:std::filesystem::directory_iterator(path)) {
        auto ext=item.path().extension().string();
        if (!_stricmp(ext.c_str(),".snd")) {
            if (!bank(item.path())) return false;
            continue;
        }
        if (ext.size()!=4 || ext[1]<'0' || ext[1]>'9') continue;
        auto* file=_wfopen(item.path().c_str(),L"rb");
        if (!file) return false;
        if (std::fread(data.data(),1,44,file)!=44 || std::memcmp(data.data(),"SQSH",4)) {
            std::fclose(file);
            continue;
        }
        unsigned length=get(data.data()+4)-36;
        if (!length || length>64000000) { std::fclose(file); return false; }
        std::vector<Byte> source(length+4);
        if (std::fread(source.data(),1,length,file)!=length) { std::fclose(file); return false; }
        ++files;
        unsigned fetched=length<212 ? length : 212;
        unsigned consumed=compressedBytes-fetched;
        std::memcpy(data.data()+consumed,source.data(),fetched);
        for (unsigned pos=0;pos<length;) {
            auto read=[&](Byte* next,unsigned n) {
                std::memcpy(next,source.data()+fetched,n);
                return true;
            };
            if (!refill(data.data(),consumed,fetched,length,read)) return false;
            unsigned bytes=packet(data.data(),fetched-pos,decoded.data(),consumed);
            if (!bytes || std::memcmp(source.data()+pos,data.data(),consumed) ||
                !checkPacket(data.data()+4,consumed-4)) {
                std::printf("At %s offset %u\\n",item.path().filename().string().c_str(),pos);
                std::fclose(file);
                return false;
            }
            pos+=consumed;
        }
        std::fclose(file);
    }
    return true;
}
int main(int argc,char** argv)
{
    for (unsigned mode=0;mode<8;++mode) {
        for (unsigned width=3;width<=8;++width) {
            Byte packet[256]={};
            unsigned bit=0;
            auto put=[&](unsigned value,unsigned count) {
                for (unsigned i=0;i<count;++i,++bit)
                    packet[bit/8]|=((value>>i)&1)<<(bit%8);
            };
            put(mode,4); put(width%4,4);
            unsigned depth=mode&4 ? 8 : 16;
            unsigned channels=mode&2 ? 2 : 1;
            for (unsigned i=0;i<channels;++i) {
                put(width-1,4);
                put(12345+i,depth);
            }
            for (unsigned i=0;i<channels;++i) {
                put(1u<<(width-1),width); put(1,2);
                put(1u<<width,width+1); put(2,2);
                put(1u<<(width-1),width); put(3,2);
            }
            for (unsigned i=0;i<channels;++i) {
                put(1u<<(width-1),width); put(0,2); put(1,4); put(17,8);
            }
            for (unsigned i=0;i<channels;++i) {
                put(1u<<(width-1),width); put(0,2); put(5,4); put(63,6);
            }
            put(32,6); put(0,6);
            if (!checkPacket(packet,(bit+7)/8)) return 1;
            Byte out[32]={};
            if (decode(packet,1,out,sizeof out) || decode(packet,sizeof packet,out,1)) return 2;
        }
    }
    Byte window[compressedBytes]={};
    unsigned fetched=0;
    auto shortRead=[](Byte*,unsigned) { return false; };
    if (refill(window,compressedBytes,fetched,12000,shortRead) || fetched) return 4;
    if (refill(window,compressedBytes+1,fetched,12000,shortRead)) return 5;
    unsigned consumed=9;
    window[0]=32;
    if (packet(window,31,window,consumed) || consumed) return 6;
    for (int i=1;i<argc;++i) if (!room(argv[i])) return 3;
    std::printf("%u bank clips, %u damaged.\n",bankClips,damaged);
    std::printf("Verified %u SQSH packets, %u installed files.\n",blocks,files);
}
