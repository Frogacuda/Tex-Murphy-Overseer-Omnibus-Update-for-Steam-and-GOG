#include <cstdio>
#include <cstring>
#include <vector>
#include "../../render/images/animation-blocks.inl"
using namespace AnimationBlocks;

struct Plain {
    const Index* p;
    bool valid() const { return true; }
    unsigned word() { p+=2; return p[-2] | (p[-1]<<8); }
};

static void __cdecl DrawIndexedFrame(const unsigned char* data,unsigned columns,unsigned rows,
                                         unsigned,unsigned stride,unsigned char* pixels)
{
    AnimationBlocks::draw(Plain{data},columns,rows,stride,pixels,nullptr);
}

static void __cdecl DrawColorFrame(const unsigned char* data,unsigned columns,unsigned rows,
                                       unsigned,unsigned stride,unsigned short* pixels,
                                       const unsigned short* palette)
{
    if (palette) AnimationBlocks::draw(Plain{data},columns,rows,stride,pixels,palette);
}

alignas(4) static Index stream[65536];
static unsigned length;
static void word(unsigned n)
{
    stream[length++]=Index(n);
    stream[length++]=Index(n>>8);
}
int main()
{
    // A 228-entry skip after the first 25 colors lands on entry 253.
    Index packet[92]={88,0,0,1,84,0,0,0,2,0,0,25};
    packet[87]=228;
    packet[88]=1; packet[89]=38;
    unsigned colors[258]={};
    Index identity[256];
    for (unsigned i=0;i<256;++i) identity[i]=Index(i);
    Stream state{};
    state.palette=colors+1;
    if (ReadAnimationFrame(packet,&state,identity)!=-92 || colors[254]!=152 || colors[0] || colors[257]) return 7;
    Index guarded[18]={};
    length=0;
    word(0x3fff);
    DrawIndexedFrame(stream,1,1,0,4,guarded+1);
    if (guarded[0] || guarded[17] || guarded[16]!=255) return 4;
    std::puts("Verified animation palette skips and indexed block bounds.");
}
