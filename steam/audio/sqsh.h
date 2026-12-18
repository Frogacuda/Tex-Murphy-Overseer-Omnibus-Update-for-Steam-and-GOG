#pragma once
#include <cstring>

// SQSH stores independent blocks of PCM. Each channel begins with an
// absolute sample, then switches between signed deltas, raw values and
// repeated samples. Codes are packed least significant bit first.
namespace sqsh {
using Byte=unsigned char;
constexpr unsigned compressedBytes=8192;
constexpr unsigned pcmBytes=16384;

// The first read starts partway through the window, just after the WAVE
// header. Keep the unconsumed tail and append only bytes still in the cue.
template<class Read>
bool refill(Byte* window,unsigned consumed,unsigned& fetched,unsigned length,Read read)
{
    if (consumed>compressedBytes || fetched>length) return false;
    unsigned keep=compressedBytes-consumed;
    if (keep) std::memmove(window,window+consumed,keep);
    unsigned count=length-fetched;
    if (count>consumed) count=consumed;
    if (count && !read(window+keep,count)) return false;
    fetched+=count;
    return true;
}

struct Bits {
    const Byte* next;
    unsigned left, buffer=0, available=0;
    bool failed=false;
    unsigned read(unsigned width)
    {
        while (available<width) {
            if (!left) { failed=true; return 0; }
            buffer|=unsigned(*next++)<<available;
            --left;
            available+=8;
        }
        unsigned result=buffer&((1u<<width)-1);
        buffer>>=width;
        available-=width;
        return result;
    }
};

struct Channel {
    unsigned width, sample, repeats;
};

inline unsigned decode(const Byte* input,unsigned bytes,Byte* pcm,unsigned capacity)
{
    Bits bits{input,bytes};
    unsigned format=bits.read(4);
    unsigned channels=format&2 ? 2 : 1;
    unsigned depth=format&4 ? 8 : 16;
    unsigned shift=bits.read(4);
    unsigned written=0;
    auto emit=[&](unsigned value) {
        if (capacity-written<depth/8) return false;
        value<<=shift;
        pcm[written++]=Byte(value);
        if (depth==16) pcm[written++]=Byte(value>>8);
        return true;
    };

    Channel channel[2]={};
    for (unsigned i=0;i<channels;++i) {
        channel[i].width=bits.read(4)+1;
        channel[i].sample=bits.read(depth);
        if (bits.failed || !emit(channel[i].sample)) return 0;
    }
    for (unsigned i=0;;i=(i+1)%channels) {
        auto& c=channel[i];
        while (!c.repeats) {
            if (!c.width || c.width>16) return 0;
            unsigned value=bits.read(c.width);
            if (bits.failed) return 0;
            unsigned sign=1u<<(c.width-1);
            if (value!=sign) {
                c.sample=c.width==depth ? value : c.sample+((value^sign)-sign);
                break;
            }

            // The most negative code escapes to a two-bit command.
            unsigned command=bits.read(2);
            if (command==3) {
                c.sample=c.width==depth ? sign : c.sample-sign;
                break;
            }
            if (command==1) ++c.width;
            else if (command==2) --c.width;
            else {
                unsigned detail=bits.read(4);
                if (bits.failed) return 0;
                if (!detail) return written;
                if (detail==1) c.repeats=bits.read(8);
                else c.width=detail+1;
            }
            if (bits.failed) return 0;
        }
        if (c.repeats) --c.repeats;
        if (!emit(c.sample)) return 0;
    }
}

inline unsigned packet(const Byte* data,unsigned available,Byte* out,unsigned& consumed)
{
    consumed=0;
    if (!data || available<4) return 0;
    unsigned size;
    std::memcpy(&size,data,4);
    if (size>available-4) return 0;
    unsigned samples=decode(data+4,size,out,pcmBytes);
    if (!samples || (samples&1)) return 0;
    consumed=4+size;
    return samples;
}
}
