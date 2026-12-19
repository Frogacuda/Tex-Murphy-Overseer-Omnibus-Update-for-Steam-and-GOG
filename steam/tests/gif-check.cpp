#include "../render/images/gif-image.h"
#include "../game/gif.inl"
#include <cstdio>
#include <vector>

GifDecoder gif{};
using namespace gif_image;
static const Functions fn{readGifPalette, skipGifExtension, beginGifCodes, readGifRow};
static unsigned short prefix[4096];
static Byte suffix[4096], stack[4096];

static bool check(int height, bool interlaced)
{
    // One pixel per row. Clear before each literal to keep codes three bits.
    std::vector<Byte> data{'G','I','F','8','9','a',1,0,1,0,128,0,1,1,2,3,4,5,6,
                           0x21,0xfe,1,42,0,0x2c,0,0,0,0,1,0,Byte(height),Byte(height>>8),
                           Byte(interlaced ? 192 : 128),7,8,9,10,11,12,2};
    std::vector<Byte> codes;
    unsigned bit=0;
    auto put=[&](unsigned code) {
        for (int j=0;j<3;++j,++bit) {
            if (!(bit%8)) codes.push_back(0);
            codes.back() |= ((code>>j)&1) << (bit%8);
        }
    };
    auto pixel=[](int n) { return (n*17+n/7)%4; };
    for (int i=0;i<height;++i) { put(4); put(pixel(i)); }
    put(5);
    for (unsigned i=0;i<codes.size();) {
        unsigned n=unsigned(codes.size()-i);
        if (n>255) n=255;
        data.push_back(Byte(n));
        data.insert(data.end(),codes.begin()+i,codes.begin()+i+n);
        i+=n;
    }
    data.push_back(0);
    Image image{};
    if (header(gif,image,data.data(),unsigned(data.size()-1),fn)) return false;
    if (!header(gif,image,data.data(),unsigned(data.size()),fn) ||
        image.palette[0]!=7 || image.palette[5]!=12 || image.height!=height) return false;
    gif.prefix=prefix;
    gif.suffix=suffix;
    gif.base=stack;
    std::vector<Byte> out(height+2,255);
    rows(gif,out.data()+1,fn);
    if (out.front()!=255 || out.back()!=255) return false;
    for (int y=0;y<height;++y) {
        int i=y;
        // Independent inverse mapping used by the original row reader.
        if (interlaced) {
            int b=(height+7)/8, c=b+(height+3)/8, d=c+(height+1)/4;
            if (y%2) i=d+y/2;
            else if (y%4) i=c+y/4;
            else if (y%8) i=b+y/8;
            else i=y/8;
        }
        if (out[y+1]!=pixel(i)) return false;
    }
    return true;
}
int main()
{
    for (int h=1;h<=1024;++h)
        if (!check(h,false) || !check(h,true)) { std::printf("GIF row failure %d\\n",h); return 1; }
    std::puts("Verified 2048 GIF images with palette overrides and both row orders.");
}
