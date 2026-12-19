#include "../audio/contracts.h"
#include "../audio/sqsh.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <vector>

using namespace overseer;

static void checkCompletions()
{
    Completions ready;
    for (unsigned i=0;i<ready.capacity;++i) ready.publish(i);
    ready.cancel(0);
    ready.cancel(1);
    ready.publish(1);
    ready.publish(1);
    for (unsigned i=2;i<ready.capacity;++i) assert(ready.take()==i);
    assert(ready.take()==1 && ready.empty());
    assert(ready.take()==ready.capacity);
    int remaining=2;
    assert(nextPacket(1,2,false,2,remaining,true)==PacketAction::refill);
    assert(nextPacket(2,2,false,2,remaining,true)==PacketAction::repeat && remaining==1);
    assert(nextPacket(2,2,false,2,remaining,true)==PacketAction::drain);
    assert(nextPacket(2,2,false,2,remaining,false)==PacketAction::finish && remaining==0);
    assert(nextPacket(2,2,true,-1,remaining,false)==PacketAction::finish);
    assert(nextPacket(0,0,false,-1,remaining,false)==PacketAction::finish);
}

static void checkMixer(unsigned hz,bool surround)
{
    Mixer mixer(hz);
    auto &room=mixer.voices[1], &speech=mixer.voices[20];
    int16_t pcm[sqsh::pcmBytes/2];
    for (auto &sample:pcm) sample=3200;
    assert(!room.submit({pcm,std::size(pcm)+1}));
    assert(room.submit({pcm,4114,nullptr,1}));
    assert(room.submit({pcm,70,nullptr,0}));
    assert(!room.submit({pcm,1}));
    assert(speech.submit({pcm,std::size(pcm),nullptr,20}));
    float samples[256*6]{};
    mixer.connected=false;
    mixer.render(samples,256,nullptr,surround);
    assert(!room.seconds() && mixer.completed.empty());
    mixer.connected=true;
    for (int i=0;i<80;++i) mixer.render(samples,256,nullptr,surround);
    assert(!room.pending() && !speech.pending());
    for (unsigned ticket:{1u,0u,20u}) assert(mixer.completed.take()==ticket);
    assert(mixer.completed.empty());
    assert(room.submit({pcm,300,nullptr,1}));
    mixer.render(samples,128,nullptr,surround);
    room.flush(nullptr);
    assert(!room.pending() && mixer.completed.empty());
    room.source.spatial=true;
    room.source.position={5,0,0};
    room.source.model.gain=.5f;
    for (float facing:{1.f,-1.f}) {
        mixer.listener.forward={0,0,facing};
        assert(room.submit({pcm,512,nullptr,0}));
        mixer.render(samples,256,nullptr,surround);
        double l=0,r=0;
        for (int i=0;i<256;++i) {
            auto p=samples+i*(surround?6:2);
            l+=std::abs(p[0]); r+=std::abs(p[1]);
        }
        assert(facing>0 ? r>l : l>r);
        room.flush(nullptr);
    }
}

// Optional installed SQSH file. No game data is needed for a normal build.
static void playFile(const char *path)
{
    auto file=std::fopen(path,"rb");
    assert(file);
    unsigned char header[44];
    assert(std::fread(header,1,sizeof header,file)==sizeof header && !std::memcmp(header,"SQSH",4));
    unsigned length;
    std::memcpy(&length,header+4,4);
    assert(length>36 && length<64000000);
    std::vector<unsigned char> data(length-36);
    assert(std::fread(data.data(),1,data.size(),file)==data.size());
    std::fclose(file);
    Mixer mixer;
    auto &voice=mixer.voices[20];
    unsigned pos=0, maxBytes=0, blocks=0;
    int16_t pcm[2][sqsh::pcmBytes/2];
    auto queue=[&](unsigned slot) {
        if (pos==data.size()) return;
        unsigned used;
        unsigned bytes=sqsh::packet(data.data()+pos,unsigned(data.size()-pos),
            reinterpret_cast<unsigned char*>(pcm[slot]),used);
        assert(bytes && used && voice.submit({pcm[slot],bytes/2,nullptr,slot}));
        if (bytes>maxBytes) maxBytes=bytes;
        pos+=used;
        ++blocks;
    };
    queue(0); queue(1);
    while (voice.pending()) {
        float samples[512];
        mixer.render(samples,256,nullptr);
        while (!mixer.completed.empty()) queue(mixer.completed.take());
    }
    assert(pos==data.size());
    std::printf("%u packets played, maximum %u bytes, %.3f seconds\n",blocks,maxBytes,voice.seconds());
}

int main(int argc,char **argv)
{
    checkCompletions();
    for (unsigned rate:{44100u,48000u}) for (bool surround:{false,true}) checkMixer(rate,surround);
    for (int i=1;i<argc;++i) playFile(argv[i]);
    std::puts("Verified mixer completion order, cancellation, drain, spatial orientation and full SQSH buffers.");
}
