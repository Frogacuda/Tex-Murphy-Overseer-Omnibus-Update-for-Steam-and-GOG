#include "canvas-record.h"
#include "canvas-pixels.h"
#include "keyed-scan.h"
#include "color-key.h"

namespace raster {
static Pixel sample(P canvas, P source, unsigned kind, int bits)
{
    auto &surface = raster::state(canvas);
    if (!kind) return surface.ink;
    if (kind==1) {
        auto bit=reinterpret_cast<uintptr_t>(source);
        P data=surface.sourcePixels;
        bool set=(data[bit/8] & (128u>>(bit&7)))!=0;
        if (bits==1) return set;
        return set ? *game<Pixel *>(0x543d00) : surface.key;
    }
    static constexpr int sizes[]={0,0,1,2,2,2,3,4};
    Pixel color=readColor(source,sizes[kind]);
    if (kind==2 || kind==5) {
        if (bits==8) return color&255;
        P palette=surface.sourcePalette;
        return palette ? readColor(palette+4*color,4) : 0;
    }
    if (kind==3 || kind==4) color=unpack16(color,kind==4);
    if (bits==8) return game<P>(0x543d0c)[pack16(color,false)];
    if (bits==15 || bits==16) return pack16(color,bits==16);
    if (bits==32 && kind!=7 && surface.padFirst) color<<=8;
    return color;
}

// Coverage is applied at the write, after color and depth tests. Keep the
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

static void drawSpan(P canvas, Pixel *&src, Pixel *&dst, unsigned count,
                     const CanvasBlend *blend=nullptr, bool sprite=false)
{
    auto &surface = raster::state(canvas);
    unsigned flags=surface.flags;
    unsigned kind=flags&7, mode=(flags>>4)&15;
    int bits=surface.bits, bytes=(bits+7)/8;
    bool keyed=kind && (flags&8);
    int step=surface.step;
    unsigned fraction=surface.fraction, &phase=surface.phase;
    Pixel key=surface.key;
    if (bits==32 && !mode && !(flags&0x100) && !sprite) {
        if (!kind) {
            std::fill_n(dst,count,surface.ink);
            dst+=count;
            return;
        }
        if (kind==7 && src) {
            if (!keyed && !fraction && step==1) {
                std::memmove(dst,src,count*sizeof(Pixel));
                src+=count;
                dst+=count;
                return;
            }
            unsigned mask = !keyed ? 0 : native::keyMask(false,key);
            unsigned offset = 0;
            blitRow(dst,count,key,mask,step,fraction,phase,
                    [src](unsigned x) { return src[x]; },offset);
            src += offset;
            return;
        }
        if (kind==2 && src && surface.sourcePalette) {
            auto indices = reinterpret_cast<P>(src);
            auto palette = surface.sourcePalette;
            unsigned offset = 0;
            blitRow(dst,count,key,keyed ? native::paletteMask : 0,step,fraction,phase,
                    [=](unsigned x) { return readColor(palette+4*indices[x],4); },offset);
            src = reinterpret_cast<Pixel *>(indices + offset);
            return;
        }
    }
    static constexpr int strides[]={0,1,1,2,2,2,3,4};
    if ((kind==1 && !surface.sourcePixels) || (kind>1 && !src)) return;
    unsigned short *mask=surface.depthBuffer;
    unsigned depth=surface.depth;
    unsigned amount=surface.amount;
    auto input=reinterpret_cast<uintptr_t>(src), output=reinterpret_cast<uintptr_t>(dst);
    for (unsigned i=0;i<count;++i) {
        Pixel ink=sample(canvas,reinterpret_cast<P>(input),kind,bits);
        // Indexed art uses six significant bits per channel. Packed
        // restores can also specify an exact, full-precision key.
        bool paletteKey=bits==32 && (kind==2 || kind==5 || (kind==7 && native::keyMask(false,key)==native::paletteMask));
        bool skip=keyed && (paletteKey ? native::matchesPaletteKey(ink,key) : ink==key);
        if (sprite && (flags&8) && native::matchesPaletteKey(ink,key)) skip=true;
        unsigned stored=mask && ((flags&0x100)||mode==8||mode==11||mode==12)?mask[i]:0;
        if (!skip && (!(flags&0x100) || (mask && depthPass(flags,depth,stored)))) {
            if (bits==1) {
                auto &byte=surface.pixels[output/8];
                unsigned bit=128u>>(output&7);
                if (kind==1 && mode==0) ink|=Pixel((byte&bit)!=0);
                Pixel value=mix(mode,ink,bool(byte&bit),amount,stored,bits);
                byte=static_cast<unsigned char>((byte&~bit)|((value&1)?bit:0));
            } else {
                P p=reinterpret_cast<P>(output);
                Pixel value=ink;
                if (mode) {
                    Pixel old=readColor(p,bytes);
                    bool partial=blend && (old==transparent || ((old>>24) && (old>>24)!=255));
                    Pixel under=partial && old==transparent ? 0 : old;
                    bool shifted=bits==32 && surface.padFirst && mode>=5;
                    value=mix(mode,shifted?ink>>8:ink,shifted?under>>8:under,mode==8?depth:amount,stored,bits);
                    if (shifted) value<<=8;
                    // An inverse wash at full strength has no inverse.
                    // Preserve RGB and coverage while advancing the sampler.
                    if (partial) value=mode==7 && (amount&255)==255 ? old : blend->apply(old,value);
                } else if (sprite && value!=readColor(p,4)) {
                    value|=0xff000000u;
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

// All canvas entry points return the advanced destination and retain the
// fractional source cursor for the next clipped run.
static Pixel **run(P canvas, Pixel **out, Pixel *src, Pixel *dst, unsigned count,
                   const CanvasBlend *blend=nullptr, bool sprite=false)
{
    if (count && (dst || state(canvas).bits==1)) {
        drawSpan(canvas,src,dst,count,blend,sprite);
        state(canvas).nextSource = src;
        state(canvas).phaseX = at<int>(canvas,0xe4) >> 16;
    }
    *out = dst;
    return out;
}
}
