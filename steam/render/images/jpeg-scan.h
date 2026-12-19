#pragma once
#include "../../game/jpeg.h"
#include <cstring>

namespace jpeg_scan
{
// Build the component order for one minimum coded unit.
inline bool layout(JpegReader &image)
{
    if (!image.width || !image.height || !image.componentCount || image.componentCount > 4) return false;
    image.blocks = 0;
    image.horizontal = image.vertical = 1;
    for (int i=0; i<image.componentCount; ++i)
    {
        int sampling = image.components[i].sampling;
        int h = sampling >> 4, v = sampling & 15;
        if (!h || !v || h*v > 10-image.blocks) return false;
        if (h > image.horizontal) image.horizontal = h;
        if (v > image.vertical) image.vertical = v;
        for (int n=0; n<h*v; ++n) image.componentIndex[image.blocks++] = i;
    }
    for (int i=0; i<image.componentCount; ++i)
    {
        unsigned sampling = image.components[i].sampling;
        if (image.horizontal % (sampling>>4) || image.vertical % (sampling&15)) return false;
    }
    image.across = (image.width-1) / (8*image.horizontal) + 1;
    image.down = (image.height-1) / (8*image.vertical) + 1;
    image.units = image.across * image.down;
    return true;
}

// Expand subsampled planes directly into interleaved, padded rows.
// Blocks within one component run left-to-right, then top-to-bottom.
inline void place(JpegReader &image, int x, int y)
{
    auto output = static_cast<unsigned char *>(image.workspace);
    auto samples = static_cast<const short *>(image.buffer);
    int stride = image.componentCount;
    int pitch = image.across * image.horizontal * 8 * stride;
    for (int plane=0; plane<stride; ++plane)
    {
        int columns = image.components[plane].sampling >> 4;
        int rows = image.components[plane].sampling & 15;
        int dx = image.horizontal / columns, dy = image.vertical / rows;
        for (int by=0; by<rows; ++by)
            for (int bx=0; bx<columns; ++bx, samples+=64)
            {
                auto block = output + (y+by*8*dy)*pitch + (x+bx*8*dx)*stride + plane;
                for (int line=0; line<8; ++line)
                    for (int repeat=0; repeat<dy; ++repeat)
                    {
                        auto dest = block + (line*dy+repeat)*pitch;
                        for (int column=0; column<8; ++column)
                            for (int copy=0; copy<dx; ++copy)
                                dest[(column*dx+copy)*stride] = static_cast<unsigned char>(samples[8*line+column]);
                    }
            }
    }
}

// Canonical codes of each length follow the codes of the previous
// length shifted by one. Short codes fill every eight-bit prefix match.
inline bool build(HuffTable &table)
{
    std::memset(table.quickLength, 0, sizeof(table.quickLength));
    unsigned code=0, base=0;
    for (int length=1; length<=16; ++length)
    {
        code <<= 1;
        unsigned count = table.counts[length];
        if (code+count > (1u<<length) || base+count > 256) return false;
        if (!count) { table.maximum[length] = -1; continue; }
        table.base[length] = base;
        table.minimum[length] = code;
        table.maximum[length] = code+count-1;
        if (length<=8)
        {
            unsigned copies = 1u << (8-length);
            for (unsigned i=0; i<count; ++i)
                for (unsigned k=0; k<copies; ++k)
                {
                    unsigned prefix = (code+i)*copies+k;
                    table.quickLength[prefix] = length;
                    table.quickValue[prefix] = table.values[base+i];
                }
        }
        base += count;
        code += count;
    }
    table.maximum[17] = 0xfffff;
    return true;
}

inline void quantize(JpegReader &image, const int *zigzag, const double *scale)
{
    int remaining = int(image.readWord())-2;
    while (remaining > 0)
    {
        unsigned selector = *image.cursor++;
        unsigned index = selector & 15;
        bool wide = selector > 15;
        remaining -= wide ? 129 : 65;
        if (index >= 2 || remaining < 0) { image.error = 9; return; }
        for (int i=0; i<64; ++i)
        {
            int value = *image.cursor++;
            // Retain the original decoder's byte order for wide entries.
            if (wide) value += *image.cursor++ << 8;
            image.quantization[index][zigzag[i]] = float(value);
        }
    }
    for (auto &table : image.quantization)
        for (int i=0; i<64; ++i)
            table[i] = float(scale[i%8] * scale[i/8] * table[i]);
}

enum class Segment { frame, huffman, scan, quantization, restart, skip };

template<class Handle>
unsigned char marker(JpegReader &image, Handle handle)
{
    unsigned char prefix = *image.cursor++;
    unsigned char id = *image.cursor++;
    if (prefix != 0xff) image.error = 11;
    else switch (id)
    {
    case 0xc0: handle(Segment::frame); break;
    case 0xc4: handle(Segment::huffman); break;
    case 0xda: handle(Segment::scan); break;
    case 0xdb: handle(Segment::quantization); break;
    case 0xdd: handle(Segment::restart); break;
    default:
        if (id == 0xdc || (id >= 0xe1 && id <= 0xef) || id == 0xfe) handle(Segment::skip);
        else image.error = 12;
    }
    return id;
}

// JPEG amplitudes below the midpoint encode negative values.
template<class Read>
inline int amplitude(unsigned width, Read read)
{
    if (!width) return 0;
    int value = read(width);
    return value < (1 << (width-1)) ? value + 1 - (1 << width) : value;
}

template<class Symbol, class Read>
void decode(JpegReader &image, Symbol symbol, Read read, const int *zigzag)
{
    if (unsigned(image.blocks)>10 || image.componentCount>4 || !image.buffer)
    {
        image.error = 12;
        return;
    }
    auto coefficients = static_cast<short *>(image.buffer);
    std::memset(coefficients, 0, image.blocks * 64 * sizeof(short));
    if (!image.untilRestart)
    {
        if (!image.atMarker)
        {
            auto p = image.cursor;
            image.cursor += 2;
            if (p[0]==0xff && p[1]==image.marker)
            {
                image.marker = (image.marker+1) & 0xf7;
                image.atMarker = 1;
            }
        }
        image.untilRestart = image.restartInterval;
    }
    if (image.atMarker)
    {
        for (int i=0; i<image.componentCount; ++i) image.components[i].predictor = 0;
        image.available = image.atMarker = 0;
    }

    for (int i=0; i<image.blocks; ++i, coefficients+=64)
    {
        unsigned index = image.componentIndex[i];
        if (index >= image.componentCount) { image.error = 12; return; }
        auto &component = image.components[index];
        unsigned dc = component.tables >> 4, ac = component.tables & 15;
        if (dc>=2 || ac>=2) { image.error = 12; return; }
        unsigned width = symbol(&image.dc[dc]);
        if (width > 15) { image.error = 12; return; }
        component.predictor += amplitude(width, read);
        coefficients[0] = static_cast<short>(component.predictor);
        for (unsigned k=1; k<64; ++k)
        {
            unsigned code = symbol(&image.ac[ac]);
            unsigned run = code >> 4, size = code & 15;
            if (!size)
            {
                if (run != 15) break;
                k += 15;
                continue;
            }
            k += run;
            if (k >= 64) { image.error = 12; return; }
            coefficients[zigzag[k]] = static_cast<short>(amplitude(size, read));
        }
    }
    --image.untilRestart;
}
}
