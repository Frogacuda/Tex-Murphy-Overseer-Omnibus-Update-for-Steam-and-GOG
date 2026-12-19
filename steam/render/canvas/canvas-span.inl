#include "canvas-pixels.h"
#include "keyed-scan.h"

namespace raster {
static Pixel sample(P canvas, P source, unsigned kind, int bits)
{
    if (!kind) return at<Pixel>(canvas,0x90);
    if (kind==1) {
        auto bit=reinterpret_cast<uintptr_t>(source);
        P data=at<P>(canvas,0xf4);
        bool set=(data[bit/8] & (128u>>(bit&7)))!=0;
        if (bits==1) return set;
        return set ? *game<Pixel *>(0x543d00) : at<Pixel>(canvas,0xd4);
    }
    static constexpr int sizes[]={0,0,1,2,2,2,3,4};
    Pixel color=readColor(source,sizes[kind]);
    if (kind==2 || kind==5) {
        if (bits==8) return color&255;
        P palette=at<P>(canvas,0xf0);
        return palette ? readColor(palette+4*color,4) : 0;
    }
    if (kind==3 || kind==4) color=unpack16(color,kind==4);
    if (bits==8) return game<P>(0x543d0c)[pack16(color,false)];
    if (bits==15 || bits==16) return pack16(color,bits==16);
    if (bits==32 && kind!=7 && at<int>(canvas,0xc8)) color<<=8;
    return color;
}

// Coverage for the UI layer is applied separately by blendSpan. Keep the
// fixed-point lookup products used by the artwork for the RGB operations.
static Pixel mix(unsigned mode,Pixel ink,Pixel old,unsigned amount,unsigned depth,int bits)
{
    switch (mode) {
    case 0: return ink;
    case 1: return old^ink;
    case 2: return old|ink;
    case 3: return old&ink;
    case 4: return ~old;
    case 8: return amount>=depth ? ink : old;
    case 9: return bits<=16 && old && old<=32 ? (ink>>1)&0xfdef : old;
    }
    if (bits==8) return mode==6 ? (std::min)(31u,(old&31)+(ink&31)) : old;
    bool packed=bits==15 || bits==16;
    if (packed) {
        ink=unpack16(ink,bits==16);
        old=unpack16(old,bits==16);
    }
    P coarse=game<P>(0x57d168), fine=game<P>(0x54bd0c);
    unsigned level=amount&255;
    Pixel result=old;
    switch (mode) {
    case 5: case 13: {
        P table=mode==5 ? coarse : fine;
        int shift=mode==5 ? 1 : 0;
        result=multiply(ink,table+((level>>shift)<<8))+
               multiply(old,table+(((255-level)>>shift)<<8));
        break;
    }
    case 6: result=multiply(old,coarse+((ink&254)<<7)); break;
    case 7: {
        if (level==255) break;
        Pixel remainder=old-multiply(ink,fine+256*level);
        result=0;
        for (int shift=0;shift<24;shift+=8)
            result|=(std::min)(255u,(((remainder>>shift)&255)*256+128)/(255-level))<<shift;
        break;
    }
    case 10: case 11: case 12: case 14: {
        if (mode==12 && ink>24 && ink<=255) { result=ink; break; }
        if (mode!=10) level=game<P>(0x585588)[(std::min)(4095u,mode==14?amount:depth)];
        unsigned offset=game<unsigned *>(0x585188)[level];
        if (offset<=127*256)
            result=game<Pixel *>(0x55bd0c)[level]+multiply(mode==10?old:ink,coarse+offset);
        break;
    }
    }
    return packed?pack16(result,bits==16):result;
}

static void drawSpan(P canvas, Pixel *&src, Pixel *&dst, unsigned count)
{
    unsigned flags=at<unsigned short>(canvas,0x5e);
    unsigned kind=flags&7, mode=(flags>>4)&15;
    int bits=at<int>(canvas,16), bytes=(bits+7)/8;
    bool keyed=kind && (flags&8);
    int step=at<int>(canvas,0xe0);
    unsigned fraction=at<unsigned>(canvas,0xdc), &phase=at<unsigned>(canvas,0xe4);
    Pixel key=at<Pixel>(canvas,0xd4);
    if (bits==32 && !mode && !(flags&0x100)) {
        if (!kind) {
            std::fill_n(dst,count,at<Pixel>(canvas,0x90));
            dst+=count;
            return;
        }
        if (kind==7 && src) {
            if (keyed && !(key&0xff030303u)) {
                copyKeyed(src,dst,count,key,step,fraction,phase);
                return;
            }
            if (!keyed && !fraction && step==1) {
                std::memmove(dst,src,count*sizeof(Pixel));
                src+=count;
                dst+=count;
                return;
            }
        }
    }
    static constexpr int strides[]={0,1,1,2,2,2,3,4};
    if ((kind==1 && !at<P>(canvas,0xf4)) || (kind>1 && !src)) return;
    unsigned short *mask=at<unsigned short *>(canvas,0x78);
    unsigned depth=at<unsigned short>(canvas,0xd8);
    unsigned amount=at<unsigned>(canvas,0xe8);
    auto input=reinterpret_cast<uintptr_t>(src), output=reinterpret_cast<uintptr_t>(dst);
    for (unsigned i=0;i<count;++i) {
        Pixel ink=sample(canvas,reinterpret_cast<P>(input),kind,bits);
        // Indexed art uses six significant bits per channel. Packed
        // restores can also specify an exact, full-precision key.
        bool paletteKey=bits==32 && (kind==2 || kind==5 || (kind==7 && !(key&0xff030303u)));
        bool skip=keyed && (paletteKey ? ((ink^key)&0xfcfcfcu)==0 : ink==key);
        unsigned stored=mask && ((flags&0x100)||mode==8||mode==11||mode==12)?mask[i]:0;
        if (!skip && (!(flags&0x100) || (mask && depthPass(flags,depth,stored)))) {
            if (bits==1) {
                auto &byte=at<P>(canvas,0x44)[output/8];
                unsigned bit=128u>>(output&7);
                if (kind==1 && mode==0) ink|=Pixel((byte&bit)!=0);
                Pixel value=mix(mode,ink,bool(byte&bit),amount,stored,bits);
                byte=static_cast<unsigned char>((byte&~bit)|((value&1)?bit:0));
            } else {
                P p=reinterpret_cast<P>(output);
                Pixel value=ink;
                if (mode) {
                    Pixel old=readColor(p,bytes);
                    bool shifted=bits==32 && at<int>(canvas,0xc8) && mode>=5;
                    value=mix(mode,shifted?ink>>8:ink,shifted?old>>8:old,mode==8?depth:amount,stored,bits);
                    if (shifted) value<<=8;
                }
                writeColor(p,bytes,value);
            }
            if (mask && (flags&0x700)==0x700) mask[i]=static_cast<unsigned short>(depth);
        }
        output+=bytes;
        if (kind) {
            unsigned previous=phase;
            phase+=fraction;
            input+=(unsigned(step)+(phase<previous))*strides[kind];
        }
    }
    src=reinterpret_cast<Pixel *>(input);
    dst=reinterpret_cast<Pixel *>(output);
}
}
