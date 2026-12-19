#include <cstddef>

// Animated textures store runs of 4x4 blocks. A run can cross several
// rows. Stride is measured in pixels in both destination formats.
namespace AnimationBlocks {
using Index = unsigned char;
using Color = unsigned short;

template<class Pixel>
static Pixel lookup(const Color* palette, Index index)
{
    if constexpr (sizeof(Pixel)==1) return index;
    else return palette[index];
}

template<class Input,class Pixel>
static void draw(Input source, unsigned columns, unsigned rows,
                 unsigned stride, Pixel* destination, const Color* palette)
{
    if (!destination || !columns || !rows || columns>stride/4) return;
    if (rows>0x3fffffffu/stride/sizeof(Pixel)) return;

    unsigned x=0, y=0;
    while (y<rows) {
        unsigned command=source.word();
        if (!source.valid()) return;
        unsigned count=(command&0xfff)+1;
        if (command<0x4000) {
            unsigned code=command>>8;
            count=code<59 ? code+1 : 128u<<(code-59);
        }
        // Clamp the final run to the surface, including oversized skips.
        while (count-- && y<rows) {
            Pixel* block=destination+4*(y*stride+x);
            if (command<0x4000) {
                Pixel fill=lookup<Pixel>(palette,Index(command));
                for (unsigned line=0;line<4;++line)
                    for (unsigned i=0;i<4;++i) block[line*stride+i]=fill;
            } else if (command<0x6000) {
                unsigned mask=source.word();
                if (command<0x5000) {
                    unsigned colors=source.word();
                    if (!source.valid()) return;
                    Pixel pair[]={lookup<Pixel>(palette,Index(colors)),lookup<Pixel>(palette,Index(colors>>8))};
                    for (unsigned line=0;line<4;++line)
                        for (unsigned i=0;i<4;++i,mask>>=1)
                            block[line*stride+i]=pair[mask&1];
                } else {
                    // Only marked pixels change. Literal bytes are word-aligned per block.
                    unsigned literals=0, packed=0;
                    for (unsigned line=0;line<4;++line)
                        for (unsigned i=0;i<4;++i,mask>>=1)
                            if (mask&1) {
                                if (!(literals++&1)) packed=source.word();
                                if (!source.valid()) return;
                                block[line*stride+i]=lookup<Pixel>(palette,Index(packed));
                                packed>>=8;
                            }
                }
            }
            if (++x==columns) { x=0; ++y; }
        }
    }
}
}


namespace AnimationBlocks {
struct Range {
    unsigned first, last;
    const Color* symbols;
};
struct Header { unsigned tag, width, height, frames; };
struct Stream {
    unsigned stride;
    unsigned reserved[4];
    unsigned flags, reserved18;
    void* palette;
    void* pixels;
    unsigned reserved24, number, texture;
    Range* start;
    unsigned bits;
    const Header* header;
    void* scratch;
    const Index* current;
    Range ranges[32];
};
static_assert(sizeof(Range)==12 && offsetof(Stream,ranges)==0x44);

static unsigned read32(const Index* data)
{
    return data[0] | (unsigned(data[1])<<8) | (unsigned(data[2])<<16) | (unsigned(data[3])<<24);
}

// Each bucket contains a count followed by its 16-bit symbols. The next
// frame can reuse the same table, so keep its pointers on the stream.
static bool buildRanges(Stream& frame,const Index* data,unsigned size)
{
    frame.start=nullptr;
    if (size<2) return false;
    unsigned first=data[0], last=data[1], code=0;
    if (!first || first>last || last>=32) return false;
    unsigned pos=2;
    for (unsigned bits=first;bits<=last;++bits) {
        if (size-pos<2) return false;
        unsigned count=data[pos] | (data[pos+1]<<8);
        pos+=2;
        if (count>(size-pos)/2 || count>(1u<<bits)-code) return false;
        frame.ranges[bits]={code,code+count-1,reinterpret_cast<const Color*>(data+pos)};
        pos+=count*2;
        code=(code+count)<<1;
    }
    // Code lengths start at one. Store the limit in the unused zero
    // bucket so decoding never needs a sentinel beyond the final range.
    frame.ranges[0].last=last;
    frame.bits=first;
    frame.start=&frame.ranges[first];
    return true;
}

// Little-endian words are consumed most significant bit first. Decode
// only the symbols used by the surface, without reading the next frame.
struct Codes {
    const Index* src;
    unsigned remaining;
    const Range* start;
    unsigned minimum, maximum;
    unsigned bits=0, available=0;
    bool valid() const { return start!=nullptr; }

    unsigned word()
    {
        if (!start) return 0;
        unsigned value=0;
        for (unsigned n=1;n<=maximum;++n) {
            if (!available) {
                if (remaining<4) break;
                bits=read32(src);
                remaining-=4;
                src+=4;
                available=32;
            }
            value=(value<<1) | (bits>>31);
            bits<<=1;
            --available;
            if (n<minimum) continue;
            auto& range=start[n-minimum];
            if (int(value)<=int(range.last)) {
                if (value<range.first || !range.symbols) break;
                return range.symbols[value-range.first];
            }
        }
        start=nullptr;
        return 0;
    }
};

static void updatePalette(Stream& frame,const Index* data,unsigned size,const Index* levels)
{
    if (size<2 || !levels || !frame.palette) return;
    unsigned packets=data[0] | (data[1]<<8);
    int index=0;
    unsigned pos=2;
    for (unsigned packet=0;packet<packets;++packet) {
        if (size-pos<2) return;
        // R22 skips more than 127 entries to reach the end of the palette.
        index+=data[pos++];
        int count=data[pos++];
        if (!count) count=256;
        if (count>256-index || unsigned(count)*3>size-pos) return;
        for (int i=0;i<count;++i,++index) {
            unsigned r=data[pos++]*4&255, g=data[pos++]*4&255, b=data[pos++]*4&255;
            if (frame.flags&8) {
                if (r<8 && g<8 && b<8) r=g=b=8;
                if (r>250 && !g && b>250) r=g=b=0;
                static_cast<Color*>(frame.palette)[index]=Color(
                    ((levels[r]>>3)<<10) | ((levels[g]>>3)<<5) | (levels[b]>>3));
            } else {
                r=levels[r]; g=levels[g]; b=levels[b];
                if (!r && !g && !b) r=g=b=1;
                if (r==255 && !g && b==255) r=g=b=0;
                static_cast<unsigned*>(frame.palette)[index]=r | (g<<8) | (b<<16);
            }
        }
    }
}
}

// The caller uses the sign of the byte count to signal a palette update.
extern "C" int __cdecl ReadAnimationFrame(const unsigned char* data,AnimationBlocks::Stream* stream,
                                          const unsigned char* levels)
{
    using namespace AnimationBlocks;
    unsigned flags=data[3], pos=4;
    const unsigned end=4+(read32(data)&0xffffff);
    auto chunk=[&](unsigned& size) {
        if (end-pos<4) return false;
        size=read32(data+pos);
        pos+=4;
        return size<=end-pos;
    };
    unsigned size;
    if (flags&64) {
        if (!chunk(size) || !buildRanges(*stream,data+pos,size)) return 0;
        pos+=size;
    }
    if (flags&1) {
        if (!chunk(size)) return 0;
        updatePalette(*stream,data+pos,size,levels);
        pos+=size;
    }
    if (flags&2) {
        if (!chunk(size)) return 0;
        if (!stream->start || !stream->bits || stream->bits>31 ||
            stream->ranges[0].last>31 || stream->start!=stream->ranges+stream->bits) return 0;
        Codes source{data+pos,size,stream->start,stream->bits,stream->ranges[0].last};
        unsigned w=stream->header->width/4,h=stream->header->height/4;
        if (!(stream->flags&8))
            draw(source,w,h,stream->stride,static_cast<Index*>(stream->pixels),nullptr);
        else if (stream->palette)
            draw(source,w,h,stream->stride,static_cast<Color*>(stream->pixels),static_cast<Color*>(stream->palette));
        pos+=size;
    }
    return flags&1 ? -int(pos) : int(pos);
}
