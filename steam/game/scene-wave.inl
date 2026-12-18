// Scene sounds use a fixed PCM descriptor, even when the input has
// extra chunks or an extended fmt record.
#pragma pack(push,1)
struct WaveChunk { unsigned tag, length; };
struct SceneWave {
    WaveChunk riff;
    unsigned wave;
    WaveChunk format;
    unsigned short encoding, channels;
    unsigned rate, bytesPerSecond;
    unsigned short alignment, bits;
    WaveChunk data;
};
#pragma pack(pop)
static_assert(sizeof(SceneWave)==44);

extern "C" unsigned ReadSceneWaveHeader(const unsigned char* source,SceneWave* out)
{
    constexpr unsigned wave=0x45564157, format=0x20746d66, data=0x61746164;
    out->riff={0x46464952,0};
    out->wave=wave;
    out->format={format,16};
    out->encoding=1;
    out->channels=1;
    out->rate=22050;
    out->bytesPerSecond=44100;
    out->alignment=2;
    out->bits=16;
    out->data={data,0};

    auto* file=reinterpret_cast<const SceneWave*>(source);
    if (file->wave!=wave) return 0;
    unsigned length=file->riff.length;
    // The streaming caller reads a 256-byte prefix. Only inspect chunk
    // headers inside that prefix. The audio payload can be much larger.
    bool foundFormat=false;
    for (unsigned pos=12;pos<=256-sizeof(WaveChunk) && pos<=length;) {
        auto* chunk=reinterpret_cast<const WaveChunk*>(source+pos);
        if (chunk->tag==data && foundFormat) {
            out->riff.length=length;
            out->data.length=chunk->length;
            return pos+sizeof(WaveChunk);
        }
        if (chunk->length>256-pos-sizeof(WaveChunk)) break;
        if (chunk->tag==format && !foundFormat) {
            if (chunk->length<16) break;
            auto* fields=reinterpret_cast<const SceneWave*>(source+pos-12);
            out->channels=fields->channels;
            out->rate=fields->rate;
            out->bytesPerSecond=fields->bytesPerSecond;
            out->alignment=fields->alignment;
            out->bits=fields->bits;
            foundFormat=true;
        }
        pos+=sizeof(WaveChunk)+chunk->length;
    }
    return 0;
}
