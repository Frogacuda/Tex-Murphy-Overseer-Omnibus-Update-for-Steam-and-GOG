#pragma once
#include "../../game/jpeg.h"

namespace jpeg_scan
{
// Scaled eight-point inverse DCT. The quantization tables already include
// the scale factors. Keep the old single-precision stores between stages
// and wider intermediates within each rotation.
template<class Writer>
inline void inverse(const float *in, Writer write)
{
    constexpr double root2=1.41421354f;
    float sum04=in[0]+in[4], diff04=in[0]-in[4];
    float sum26=in[2]+in[6];
    float rotate26=float((double(in[2])-in[6])*root2-sum26);
    float even0=sum04+sum26, even3=sum04-sum26;
    float even1=diff04+rotate26, even2=diff04-rotate26;

    float sum53=in[5]+in[3], diff53=in[5]-in[3];
    float sum17=in[1]+in[7], diff17=in[1]-in[7];
    float odd0=sum17+sum53;
    float middle=float((double(sum17)-sum53)*root2);
    float shared=float((double(diff53)+diff17)*1.84775901f);
    float outer=float(double(diff17)*1.08239222f-shared);
    double odd1=double(diff53)*-2.61312604f+shared-odd0;
    double odd2=middle-odd1;
    float odd3=float(odd2+outer);

    write(0, double(even0)+odd0);
    write(7, double(even0)-odd0);
    write(1, double(even1)+float(odd1));
    write(6, double(even1)-float(odd1));
    write(2, double(even2)+float(odd2));
    write(5, double(even2)-float(odd2));
    write(4, double(even3)+odd3);
    write(3, double(even3)-odd3);
}

inline void transform(JpegReader &image)
{
    auto block=static_cast<short *>(image.buffer);
    for (int i=0; i<image.blocks; ++i, block+=64)
    {
        unsigned table=image.components[image.componentIndex[i]].quantizer;
        if (table>=2) { image.error=9; return; }
        const float *scale=image.quantization[table];
        float rows[8][8];
        for (int x=0; x<8; ++x)
        {
            float column[8];
            for (int y=0; y<8; ++y) column[y]=block[y*8+x]*scale[y*8+x];
            inverse(column,[&](int y, double value) { rows[y][x]=float(value); });
        }
        for (int y=0; y<8; ++y)
            inverse(rows[y],[&](int x, double value) {
                // Truncate before removing the factor of eight and restoring
                // the JPEG level shift. Clamp before converting extreme values.
                int sample=value<=-1024 ? 0 : value>=1016 ? 255 : ((int(value)+4)>>3)+128;
                block[y*8+x]=short(sample);
            });
    }
}
}
