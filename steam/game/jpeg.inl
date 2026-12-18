#include "jpeg.h"

void JpegReader::Frame()
{
    unsigned length = readWord();
    precision = *cursor++;
    height = readWord();
    width = readWord();
    componentCount = *cursor++;
    if (length != 8u + 3u * componentCount || componentCount > 4) {
        error = 3;
        return;
    }
    for (unsigned i = 0; i < componentCount; ++i) {
        components[i].id = *cursor++;
        components[i].sampling = *cursor++;
        components[i].quantizer = *cursor++;
    }
    haveFrame = 1;
}

void JpegReader::Scan()
{
    unsigned length = readWord();
    unsigned count = *cursor++;
    if (length != 6 + 2 * count || count < 1 || count > 4) {
        error = 4;
        return;
    }
    if (componentCount < count || componentCount > 4) {
        error = 5;
        return;
    }
    for (unsigned i = 0; i < count; ++i) {
        unsigned id = *cursor++;
        unsigned char tables = *cursor++;
        unsigned j = 0;
        while (j < componentCount && components[j].id != id) ++j;
        if (j == componentCount) {
            error = 6;
            return;
        }
        components[j].tables = tables;
        components[j].predictor = 0;
    }
    cursor += 3; // spectral selection and successive approximation
}

void JpegReader::Huffman()
{
    unsigned remaining = readWord();
    if (remaining < 2) { error = 8; return; }
    remaining -= 2;
    while (remaining) {
        unsigned selector = *cursor++;
        unsigned index = selector & ~16u;
        if (index > 1) { error = 7; return; }
        if (remaining < 17) { error = 8; return; }
        auto& table = (selector & 16 ? ac : dc)[index];
        table.counts[0] = 0;
        unsigned symbols = 0;
        for (int depth = 1; depth <= 16; ++depth) {
            table.counts[depth] = *cursor++;
            symbols += table.counts[depth];
        }
        remaining -= 17;
        if (symbols > 256 || symbols > remaining) {
            error = 8;
            return;
        }
        for (unsigned i = 0; i < symbols; ++i) table.values[i] = *cursor++;
        remaining -= symbols;
    }
}

int JpegReader::ReadBits(int count)
{
    unsigned result = 0, need = count;
    if (available < need) {
        result = shiftPairLeft(0, bits, available);
        need -= available;
        bits = available = 0;
        do {
            unsigned byte = *cursor++;
            bits |= byte;
            available += 8;
            if (byte == 0xff) {
                // A zero escapes a literal FF. The expected restart or EOI
                // instead pads the bit reservoir until the decoder resyncs.
                unsigned next = *cursor++;
                if (next && (next == marker || next == 0xd9)) {
                    marker = (marker + 1) & 0xf7;
                    available -= 8;
                    bits = (bits >> 8) << ((32 - available) & 31);
                    atMarker = 1;
                    available = 64;
                    break;
                }
            }
            bits <<= 8;
        } while (available < 24);
    }
    result = shiftPairLeft(result, bits, need);
    bits <<= need & 31;
    available -= need;
    return int(result);
}

int JpegReader::DecodeSymbol(HuffTable* table)
{
    int code = ReadBits(8);
    int used = table->quickLength[code];
    if (used) {
        unsigned extra = 8 - used;
        bits = shiftPairRight(bits, code, extra);
        available += extra;
        return table->quickValue[code];
    }
    for (int length = 9; length <= 16; ++length) {
        code = (code << 1) | ReadBits(1);
        if (code <= table->maximum[length]) {
            int index = code - table->minimum[length] + table->base[length];
            return table->values[index];
        }
    }
    ReadBits(1); // consume the final bit used for the invalid-code sentinel
    return 0;
}

void JpegReader::releaseBuffers()
{
    if (buffer) releaseStorage(buffer);
    if (workspace) releaseStorage(workspace);
}

void JpegReader::Restart()
{
    if (readWord() != 4) {
        error = 10;
        return;
    }
    restartInterval = untilRestart = readWord();
    marker = 0xd0;
}

void JpegReader::Skip()
{
    unsigned length = readWord();
    cursor += length - 2;
}
