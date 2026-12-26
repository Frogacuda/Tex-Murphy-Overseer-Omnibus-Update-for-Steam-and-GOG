#include <cassert>
#include "../render/scripts/response-label.h"
#include <initializer_list>
#include <cstdio>
#include "../render/sequence-clock.h"
#include "../render/input/room-pause.h"

static void checkRoomPause()
{
    for (unsigned spent : {1u,500u,10000u,120000u}) {
        controls::RoomPause gate;
        unsigned last=1000, elapsed=16;
        gate.enter();
        gate.enter(); // Overwrite confirmation inside Save.
        auto read=[](int key) { return key=='S' || key==17 ? 0x8001 : 1; };
        gate.leave(read);
        assert(!gate.held('S',0x8000) && !gate.resume);
        gate.leave(read);
        gate.restart(1000+spent,last,elapsed);
        assert(elapsed==0 && last==1000+spent);
        elapsed=1016+spent-last;
        gate.restart(1016+spent,last,elapsed);
        assert(elapsed==16);
        assert(!gate.held('A',1) && !gate.held(0,0x8000));
        assert(!gate.held('S',0x8001) && !gate.held(17,0x8000));
        gate.keyDown(17,true);
        assert(!gate.held(17,0x8000));
        gate.keyDown(17,false); // Release and re-press between polls.
        assert(gate.held(17,0x8000));
        assert(!gate.held('S',0) && gate.held('S',0x8001));
    }
}

struct {
    void *tables[8];
    unsigned users;
} fontIntensity;
#include "../ui/glyph-blend.inl"

static void checkClock()
{
    using scenePlayback::SequenceClock;
    for (int period = 1; period <= 250; ++period) {
        for (int remaining = 1; remaining <= period; ++remaining) {
            for (int elapsed : {0, 1, 16, 33, remaining - 1, remaining, remaining + 1, 1000}) {
                SequenceClock clock{period, remaining};
                int expected = remaining - elapsed;
                while (expected <= 0) expected += period;
                assert(clock.tick(elapsed) == (elapsed >= remaining));
                assert(clock.remaining == expected);
            }
        }
    }
    SequenceClock invalid{0, 0};
    assert(!invalid.tick(1000));
    SequenceClock large{17, 17};
    assert(large.tick(0xffffffffu) && large.remaining == 17);
}

static void checkGlyphs()
{
    unsigned char tables[8][256], font[0x400]{};
    font[0x3e0] = 7;
    for (unsigned level = 0; level < 8; ++level) {
        fontIntensity.tables[level] = tables[level];
        for (int i = 0; i < 256; ++i)
            tables[level][i] = static_cast<unsigned char>(i * level / 7);
    }
    for (unsigned i = 0; i < 768; ++i)
        font[0xa8 + i] = static_cast<unsigned char>(i * 17);
    for (unsigned char level = 0; level < 8; ++level) {
        for (int index = 0; index < 256; ++index) {
            unsigned char bgr[] = {13, 93, 187, 77};
            unsigned char xbgr[] = {255, 13, 93, 187, 77};
            const unsigned char background[] = {13, 93, 187};
            BlendPixelBGR24(font, level, bgr, index, bgr);
            BlendPixelXBGR32(font, level, xbgr, index, xbgr);
            assert(xbgr[0] == 0 && bgr[3] == 77 && xbgr[4] == 77);
            for (int i = 0; i < 3; ++i) {
                int ink = font[0xa8 + 3 * index + i];
                int expected = ink * level / 7 + background[i] * (7 - level) / 7;
                assert(bgr[i] == expected && xbgr[i+1] == expected);
            }
        }
    }
}

#include <cstring>
#include <utility>
using P = unsigned char *;
template<class T> T &at(P p, int offset) { return *reinterpret_cast<T *>(p + offset); }
namespace mesh { struct Vertex { float x, y, z; }; }
namespace pose {
struct Matrix { float m[4][4]; };
struct Plane { float x, y, z, distance; };
}
namespace views {
static P allocate(int) { assert(false); return nullptr; }
static void invoke(int, P) { assert(false); }
}
static void SetProjectionPlanes(P, void *) { assert(false); }
template<class T> T game(unsigned address)
{
    static unsigned char coarse[128*256], fine[256*256];
    if (address==0x57d168) return reinterpret_cast<T>(coarse);
    if (address==0x54bd0c) return reinterpret_cast<T>(fine);
    static unsigned char scratch[2][0x1380];
    assert(address == 0x596688 || address == 0x595308);
    return reinterpret_cast<T>(scratch[address == 0x596688]);
}
#include "../render/world/visible-faces.inl"
#include "../render/world/polygon-clipping.inl"
#include "../render/world/face-projection.inl"

static void checkProjection()
{
    unsigned char camera[0x400]{}, data[0x60]{}, face[12]{}, projected[32*16]{};
    pose::ClipVertex scratch[6]{};
    mesh::Vertex points[] = {{0,0,2},{1,0,2},{0,1,2}};
    short indices[] = {1,2,0};
    float uv[] = {1,0,0,1,0,0};
    int starts[4]{}, sizes[4]{};
    P faces[4]{};
    at<int>(data, 0) = 3;
    at<mesh::Vertex *>(data, 4) = points;
    at<short *>(data, 12) = indices;
    at<float *>(data, 20) = uv;
    at<short>(face, 0) = 3;
    at<P>(camera, 0x3b4) = projected;
    at<int *>(camera, 0x3bc) = starts;
    at<int *>(camera, 0x3c0) = sizes;
    at<P *>(camera, 0x3c8) = faces;
    at<pose::ClipVertex *>(camera, 0x3cc) = scratch;
    auto &matrix = at<pose::Matrix>(camera, 32);
    for (int i = 0; i < 3; ++i) matrix.m[i][i] = 1;
    at<pose::Plane>(camera, 0x370) = {0,0,1,1};
    at<float>(camera, 0x380) = 1;
    at<float>(camera, 16) = 640;
    at<float>(camera, 20) = -640;
    at<float>(camera, 24) = 320;
    at<float>(camera, 28) = 240;
    projection::ProjectFlatFaces(camera, nullptr, data, 1, face);
    assert(starts[0] == 0 && sizes[0] == 3 && faces[0] == face);
    assert(at<float>(projected, 0) == 640 && at<float>(projected, 36) == -80);
    assert(at<float>(projected, 24) == 1 && at<float>(projected, 60) == 1);
    assert(at<unsigned>(projected, 16) == 0);
    assert(at<unsigned>(projected, 20) == 0);
    uv[4] = 1.5f; // Only the vertex behind the near plane extends beyond the tile.
    points[0].z = 0;
    projection::ProjectDepthFaces(camera, nullptr, data, 1, face);
    assert(at<unsigned>(projected, 116) == native::repeatU);
    assert(starts[1] == 3 && sizes[1] == 4 && faces[1] == face);
    assert(at<unsigned>(projected, 112) == 0xffffffffu && at<float>(camera, 0x3a4) == 2);
    assert(at<int>(camera, 0x384) == 7 && at<int>(camera, 0x388) == 1);
    points[1].z = points[2].z = 0;
    projection::ProjectFlatFaces(camera, nullptr, data, 1, face);
    assert(at<int>(camera, 0x3c4) == 2);
}

#include "../render/canvas/keyed-scan.h"
#include "../render/canvas/canvas-pixels.h"
#include <algorithm>
using Pixel = unsigned;
constexpr Pixel transparent = 0x00111012;
#include "../render/compositor/coverage.inl"
#include "../render/world/submission.h"
#include "../render/canvas/canvas-span.inl"

static void checkSubmission()
{
    assert(native::repeatAxes(-0.00001f,1.00001f)==0);
    assert(native::repeatAxes(0.5f,-0.25f)==native::repeatV);
    assert(native::repeatAxes(-1,2)==(native::repeatU|native::repeatV));
    native::Submission frame;
    std::vector<native::Vertex> reference;
    for (unsigned count : {3u,4u,5u,6u,4096u}) {
        std::vector<native::Vertex> face(count);
        for (unsigned i=0;i<count;++i) {
            face[i].x=float(i);
            face[i].color=count;
            face[i].u=count==5 ? 2.f : 1.f;
        }
        frame.append(face.data(),count,count==4096 ? 8 : 7,native::repeatAxes(face[0].u,face[0].v));
        for (unsigned i=2;i<count;++i)
            for (unsigned index : {0u,i-1,i}) reference.push_back(face[index]);
    }
    assert(frame.batches.size()==4 && frame.batches[0].count==9);
    assert(frame.batches[0].repeatMask == 0 && frame.batches[1].repeatMask == native::repeatU);
    assert(frame.batches[1].first==9 && frame.batches[2].first==18);
    assert(frame.batches[3].slot==8 && frame.batches[3].first==30);
    auto restored=frame;
    frame.clear();
    assert(!frame.vertices && frame.batches.empty());
    assert(restored.vertices==reference.size());
    std::vector<native::Vertex> actual(restored.vertices);
    restored.write(actual.data());
    assert(!std::memcmp(reference.data(),actual.data(),actual.size()*sizeof(actual[0])));

    native::Image image;
    image.keyed=true;
    image.indices={1,2,0};
    image.palette[1]=0xfc00fc;
    image.palette[2]=0xff00ff;
    std::vector<Pixel> pixels;
    image.expandInto(pixels);
    assert(pixels[0]==0 && pixels[1]==0 && pixels[2]==0xff000000);
    image.palette[1]=0xf800fc;
    image.indices[1]=1;
    image.expandInto(pixels);
    assert(pixels[0]==0xfff800fc && pixels[1]==pixels[0]);
}

static void checkCoverage()
{
    alignas(4) unsigned char canvas[256]{};
    auto &state=raster::state(canvas);
    state.bits=32;
    state.step=1;
    state.key=0xff00ff;
    state.flags=10;
    unsigned char indices[]={0,1,2,3};
    Pixel palette[]={0xfc00fc,0xff00ff,0,0x00555555};
    state.sourcePalette=reinterpret_cast<P>(palette);
    Pixel dst[]={transparent,0x80442211,transparent,0x00555555};
    Pixel *end=nullptr;
    raster::run(canvas,&end,reinterpret_cast<Pixel*>(indices),dst,4,nullptr,true);
    assert(end==dst+4 && reinterpret_cast<P>(state.nextSource)==indices+4);
    assert(dst[0]==transparent && dst[1]==0x80442211 && dst[2]==0xff000000 && dst[3]==0x00555555);
    state.flags=0;
    state.ink=0;
    raster::run(canvas,&end,nullptr,dst,1,nullptr,true);
    assert(dst[0]==0xff000000);
    state.flags=(5<<4)|10;
    state.amount=128;
    auto blend=CanvasBlend::raster(5,128);
    dst[0]=dst[2]=transparent;
    dst[3]=0x80111111;
    raster::run(canvas,&end,reinterpret_cast<Pixel*>(indices),dst,4,&blend);
    assert(dst[0]==transparent && dst[1]==0x80442211);
    assert(dst[2]==covered(transparent,0,blend.keep));
    assert(dst[3]==covered(0x80111111,raster::mix(5,palette[3],0x111111,128,0,32),blend.keep));
    assert((dst[3]>>24)>(dst[2]>>24));
    state.flags=7<<4;
    state.amount=255;
    blend=CanvasBlend::raster(7,255);
    Pixel prior[4];
    std::memcpy(prior,dst,sizeof prior);
    raster::run(canvas,&end,nullptr,dst,4,&blend);
    assert(end==dst+4 && !std::memcmp(prior,dst,sizeof prior));
}

static void checkCanvasSpan()
{
    alignas(4) unsigned char canvas[256]{};
    at<int>(canvas,16)=32;
    at<int>(canvas,0xe0)=1;
    auto &flags=at<unsigned short>(canvas,0x5e);
    Pixel colors[]={0xff00ff,0xfc00fc,0x123456,0}, pixels[]={1,2,3,4};
    Pixel *src=colors, *dst=pixels;
    flags=15;
    at<Pixel>(canvas,0xd4)=0xff00ff;
    raster::drawSpan(canvas,src,dst,3);
    assert(pixels[0]==1 && pixels[1]==0xfc00fc && pixels[2]==0x123456);
    assert(src==colors+3 && dst==pixels+3 && pixels[3]==4);
    flags=10;
    unsigned char indices[]={1,2};
    at<Pixel *>(canvas,0xf0)=colors;
    at<int>(canvas,0xe0)=0;
    at<unsigned>(canvas,0xdc)=0x80000000;
    src=reinterpret_cast<Pixel *>(indices);
    dst=pixels;
    raster::drawSpan(canvas,src,dst,1);
    raster::drawSpan(canvas,src,dst,3);
    assert(reinterpret_cast<P>(src)==indices+2 && dst==pixels+4);
    assert(pixels[0]==1 && pixels[1]==0xfc00fc && pixels[2]==0x123456 && pixels[3]==0x123456);
    flags=0;
    at<Pixel>(canvas,0x90)=0x404040;
    dst=pixels;
    raster::drawSpan(canvas,src,dst,4);
    assert(pixels[0]==0x404040 && pixels[3]==0x404040);
    flags=5<<4;
    at<Pixel>(canvas,0x90)=0x804020;
    at<unsigned>(canvas,0xe8)=128;
    for (unsigned i=0;i<128*256;++i) game<P>(0x57d168)[i]=((i&255)*(i>>8))>>7;
    dst=pixels;
    raster::drawSpan(canvas,src,dst,1);
    assert(pixels[0]==0x5f3f2f && pixels[1]==0x404040);
}

// Compare split blits with an independent 16.16 sampler. Include keys
// that are close in RGB but differ in precision or coverage.
static void checkBlits()
{
    Pixel colors[64]{};
    unsigned char indices[64]{};
    for (unsigned i=0;i<64;++i) {
        indices[i]=static_cast<unsigned char>(i);
        colors[i]=i%5==0 ? 0xff00ff : i%5==1 ? 0xffff03ff : i%5==2 ? 0xfc00fc : i;
    }
    for (unsigned kind : {2u,7u}) for (unsigned key : {0u,0xfc00fcu,0xff00ffu})
    for (unsigned rate : {16384u,43691u,65536u,98304u,131072u}) {
        alignas(4) unsigned char canvas[256]{};
        auto &surface=raster::state(canvas);
        surface.bits=32;
        surface.flags=static_cast<unsigned short>(kind | (key ? 8 : 0));
        surface.key=key;
        surface.sourcePalette=reinterpret_cast<P>(colors);
        surface.step=rate>>16;
        surface.fraction=rate<<16;
        Pixel output[32]{}, *dst=output;
        Pixel *src=kind==2 ? reinterpret_cast<Pixel *>(indices) : colors;
        raster::drawSpan(canvas,src,dst,7);
        raster::drawSpan(canvas,src,dst,25);
        unsigned mask=kind==2 || key==0xfc00fc ? 0xfcfcfc : ~0u;
        for (unsigned i=0;i<32;++i) {
            Pixel ink=colors[(i*rate)>>16];
            assert(output[i]==(key && ((ink^key)&mask)==0 ? 0 : ink));
        }
        unsigned consumed=(32*rate)>>16;
        assert(dst==output+32 && surface.phase==(32*rate<<16));
        assert(reinterpret_cast<P>(src)==(kind==2 ? indices+consumed : reinterpret_cast<P>(colors+consumed)));
    }
}

static void checkScan()
{
    for (unsigned v=0; v<65536; ++v) {
        assert(raster::pack16(raster::unpack16(v,true),true)==v);
        assert(raster::pack16(raster::unpack16(v,false),false)==(v&32767));
    }
    unsigned char rgb[4]={0,0,0,123};
    raster::writeColor(rgb,3,0x123456);
    assert(raster::readColor(rgb,3)==0x123456 && rgb[3]==123);
    assert(raster::depthPass(0x1000,5,0x8004));
    assert(!raster::depthPass(0,5,5));
    assert(raster::depthPass(0x800,4,5));
    unsigned pixels[] = {0xffff03ff, 17, 18, 0xfc00fc};
    unsigned target[] = {1,2,3,4,5,6,7,8};
    unsigned *src = pixels, *dst = target;
    alignas(4) unsigned char canvas[256]{};
    auto &surface = raster::state(canvas);
    surface.bits = 32;
    surface.flags = 15;
    surface.key = 0xfc00fc;
    surface.fraction = 0x80000000;
    raster::drawSpan(canvas,src,dst,3);
    assert(surface.phase == 0x80000000 && src == pixels+1 && dst == target+3);
    raster::drawSpan(canvas,src,dst,5);
    unsigned expected[] = {1,2,17,17,18,18,7,8};
    assert(!memcmp(expected, target, sizeof(target)));
    assert(surface.phase == 0 && src == pixels+4 && dst == target+8);
}

#include <cmath>
#include "../render/world/region-split.inl"

static void checkSplit()
{
    using namespace regions;
    unsigned char tree[0x8c]{};
    mesh::Vertex points[16] = {{-1,0,0},{1,0,0},{1,1,0},{-1,1,0}};
    unsigned short indices[16] = {0,1,2,3,9};
    UV uv[16] = {{0,0},{1,0},{1,1},{0,1},{9,9}};
    at<mesh::Vertex *>(tree, 0x38) = points;
    at<unsigned short *>(tree, 0x44) = indices;
    at<UV *>(tree, 0x50) = uv;
    for (int offset : {0x30,0x3c,0x48}) at<int>(tree, offset) = 16;
    at<int>(tree, 0x34) = 4;
    at<int>(tree, 0x40) = at<int>(tree, 0x4c) = 5;
    Face input{4,0,2,3}, positive{}, negative{};
    Face *a = &positive, *b = &negative;
    pose::Plane plane{1,0,0,0};
    SplitSceneFace(tree, nullptr, &input, &plane, &a, &b);
    assert(a->count == 4 && b->count == 4 && a->first == 0 && b->first == 5);
    assert(indices[4] == 9 && uv[4].u == 9 && at<int>(tree, 0x40) == 9);
    assert(indices[0] == indices[6] && uv[0].u == 0.5f && uv[6].u == 0.5f);
    for (int i = 0; i < 4; ++i) {
        assert(points[indices[a->first+i]].x >= 0);
        assert(points[indices[b->first+i]].x <= 0);
    }
    input = positive;
    plane.distance = 2;
    SplitSceneFace(tree, nullptr, &input, &plane, &a, &b);
    assert(!a && b == &input);
    plane.distance = 0;
    plane.x = 0;
    SplitSceneFace(tree, nullptr, &input, &plane, &a, &b);
    assert(a == &input && !b);
}

#include "../game/save-record.h"

static void checkSave()
{
    unsigned char file[0x2000]{}, header[256]{}, state[0x200b]{};
    file[0x1ba5] = 1;
    file[0x10fb] = 1;
    file[0x1105] = 42;
    state[0x10fb] = 17;
    int reads = 0, filters = 0;
    auto load = [&](bool full, int length = 0x2000) {
        int offset = 0;
        reads = filters = 0;
        return savedProfiles::loadRecord(state, header, full, true,
            [&](P dst, int size) {
                ++reads;
                if (offset+size > length) return 0;
                memcpy(dst, file+offset, size);
                offset += size;
                return size;
            }, [&](P list) {
                assert(list == state+(filters ? 0x1285 : 0x10fb));
                if (!filters) assert(list[10] == 42);
                ++filters;
            });
    };
    assert(load(false) == 0 && reads == 1 && !filters && state[0x10fb] == 17);
    assert(load(true, 8191) == -1 && !filters);
    assert(load(true) == 0 && filters == 2 && header[0] == 1);
    file[0x1285] = 129;
    assert(load(true) == -1 && !filters);
    file[0] = 1;
    assert(load(true) == 0 && !filters && !memcmp(state+256, file+256, 0x1f00));
    file[0] = 2;
    assert(load(true) == -1 && state[0x200a] && reads == 1);
}

#include <vector>
#include "../render/widgets/control-state.h"
#include "../render/panels/slide-clock.h"

// The game reads the board between draws. Exercise the real sprite
// sequence with small in-memory sheets and a clipped, keyed canvas.
namespace boardTest {
namespace raster {
struct Region {
    int left,top,right,bottom;
    int width() const { return right-left+1; }
    int height() const { return bottom-top+1; }
};
}
namespace views {
int updates;
void dispatch(P,int message,raster::Region) { assert(message==0xf0); ++updates; }
template<class T=void> T invoke(int,P,int,int=0) { assert(false); return T(); }
}
namespace puzzle { void keyArtwork(P) {} }
namespace gameUI { void endDialog(P,int) { assert(false); } }
void CopyCanvasRegion(P target,void *,int x,int y,P source,raster::Region tile) {
    for (int j=0;j<tile.height();++j) for (int i=0;i<tile.width();++i) {
        int u=tile.left+i,v=tile.top+j;
        if (u<0 || u>=8 || v<0 || v>=8 || x+i<0 || x+i>=8 || y+j<0 || y+j>=8) continue;
        unsigned char c=source[v*8+u];
        if (c!=255) target[(y+j)*8+x+i]=c;
    }
}
#include "../render/puzzles/brain-paint.inl"
void check() {
    unsigned char board[64], strip[64]{}, sheet[64]{};
    memset(board,1,sizeof board);
    memset(sheet,2,16);
    memset(sheet+16,3,16);
    sheet[17]=255;
    brainBoard::BoardSprite actor{nullptr,board,strip,{0,0,2,1},0};
    brainBoard::BoardSprite pointer{nullptr,board,strip,{0,0,2,1},2};
    actor.place(2,1,sheet,0);
    pointer.place(3,1,sheet,2);
    assert(board[11]==3 && board[12]==2);
    pointer.restore(3,1);
    assert(board[11]==2 && board[20]==2);
    actor.restore(2,1);
    pointer.place(-1,6,sheet,2);
    assert(board[48]==1 && board[49]==3);
    pointer.restore(-1,6);
    for (auto pixel:board) assert(pixel==1);
    assert(views::updates==6);
}
}

#include "../render/compositor/voice-plane.h"
#include "../render/canvas/canvas-view.h"
static void checkCanvasView()
{
    const auto board=native::ViewSpace::original();
    raster::CanvasView binding;
    for (int pitch : {640,800,1067,1433}) {
        std::vector<unsigned char> pixels(pitch*600*4);
        int rows[600];
        for (int i=0;i<600;++i) rows[i]=i*pitch*4;
        raster::CanvasRecord owner{};
        owner.width=pitch;
        owner.height=600;
        owner.stride=pitch*4;
        owner.rows=rows;
        owner.pixels=pixels.data();
        owner.lock=owner.pixels;
        owner.backing=&pixels;
        owner.originX=17;
        owner.bounds[2]=pitch-1;
        owner.clip[2]=12;
        owner.key=0xff00ff;
        P base=reinterpret_cast<P>(&owner), screen=base;
        assert(!binding.attach(screen,pitch+1,480) && screen==base);
        for (int pass=0;pass<3;++pass) {
            assert(binding.attach(screen,board.w,board.h));
            assert(screen!=base && binding.active(screen));
            assert(!binding.attach(screen,640,480));
            auto &v=raster::state(screen);
            assert(v.width==640 && v.height==480 && !v.originX && !v.originY);
            assert(v.bounds[2]==639 && v.bounds[3]==479 && v.clip[2]==639 && v.clip[3]==479);
            assert(v.lock==owner.lock && v.key==owner.key && v.backing==owner.backing);
            assert(v.rows==rows && v.stride==owner.stride && (v.borrowed&15)==15);
            v.pixels[v.rows[479]+639*4]=42;
            assert(pixels[(479*pitch+639)*4]==42 && pixels[(479*pitch+640)*4]==0);
            v.clip[2]=7;
            v.key=0;
            assert(owner.width==pitch && owner.height==600 && owner.originX==17);
            assert(owner.clip[2]==12 && owner.key==0xff00ff && !owner.borrowed);
            if (pass==2) screen=nullptr; // service already replaced its target
            binding.detach(screen);
            binding.detach(screen);
            assert(screen==(pass==2 ? nullptr : base));
        }
    }
}

static void checkPresentation()
{
    using namespace native;
    auto checkAxis=[](Projection::Axis axis,int pixels) {
        int last=axis.offset;
        for (int p=0;p<pixels;++p) {
            int cell=axis.logical(p);
            assert(cell>=last && cell<axis.offset+axis.count);
            if (cell>axis.offset) assert(axis.edge(cell)<=p);
            if (cell+1<axis.offset+axis.count) assert(axis.edge(cell+1)>p);
            last=cell;
        }
        for (int i=axis.offset;i<axis.offset+axis.count;++i) {
            auto lock=axis.constrain(i,i);
            assert(lock.end==i+1 && lock.first==i);
            auto clip=axis.capture(i,i+1,pixels);
            assert(clip.first>=0 && clip.end<=pixels && clip.end>clip.first);
            if (axis.edge(i+1)>axis.edge(i)) {
                assert(axis.logical(axis.physical(i,axis.offset))==i);
                assert(axis.logical(clip.first)==i && axis.logical(clip.end-1)==i);
            }
        }
    };
    for (ViewportFit display : {ViewportFit{640,480},{800,600},{1024,768},{1280,720},
                                {1366,768},{1920,1080},{2560,1440},{3440,1440},
                                {3840,2160},{853,481},{512,384},{720,1280}}) {
        for (unsigned pitch : {800u,1067u,1433u}) {
            for (Page page : {Page::Board,Page::Inspection,Page::Interface}) {
                auto view=content(page,pitch,600);
                auto mapping=display.client(view);
                checkAxis(mapping.horizontal(),display.clientW);
                checkAxis(mapping.vertical(),display.clientH);
                auto area=mapping.area;
                auto reduced=display.target(view,640,480).area;
                assert(std::abs(area.w/display.clientW-reduced.w/640)<.00001f);
                assert(std::abs(area.h/display.clientH-reduced.h/480)<.00001f);
                Rect frame{50,20,80,100},dest{};
                assert(mapping.place(float(view.x)-4,float(view.y)-6,frame,dest));
                assert(frame.x==54 && frame.y==26 && frame.w==76 && frame.h==94);
                assert(dest.x==area.x && dest.y==area.y);
                assert(mapping.place(float(view.x+view.w)-3,float(view.y+view.h)-2,frame,dest));
                assert(frame.w==3 && frame.h==2);
                assert(!mapping.place(float(view.x+view.w),float(view.y),frame,dest));
            }
        }
    }
}

namespace speechTest {
using native::VoicePlane;
#include "../render/compositor/text-layers.inl"

static void check()
{
    alignas(int) unsigned char window[40]{};
    std::vector<Pixel> canvas(1067*600,0x123456);
    VoiceLayer voice;
    auto paint=[&](int w,int h,bool puzzle,bool examine,int x,int y,CaptionMode mode=CaptionMode::authored) {
        at<int>(window,0x14)=x;
        at<int>(window,0x18)=y;
        at<int>(window,0x1c)=x+399;
        at<int>(window,0x20)=y+59;
        assert(voice.begin(window,w,h,native::content(puzzle ? native::Page::Board :
            examine ? native::Page::Inspection : native::Page::Interface,w,h),mode));
        int px=voice.x+8, py=voice.y+6;
        auto row=[&](int i){return canvas.data()+i*1067;};
        voice.line(row,[&]{row(py)[px]=0xffffff;},px,py);
        assert(row(py)[px]==0x123456 && voice.plane().pixels);
        return voice.plane();
    };
    auto checkPuzzle=[](VoicePlane v) {
        assert(v.space.w==640 && v.space.h==480 && !v.docked);
        auto r=v.project({240,0,1440,1080});
        assert(r.x==510 && r.y==945 && r.w==900 && r.h==135);
    };
    // Anasazi Ruin. The room paragraph extends past the right edge of
    // the 640-wide board that replaces the room while Tex is speaking.
    auto caption=paint(1067,600,false,false,272,6);
    assert(caption.x+caption.w>640);
    auto onScreen=caption.project({0,0,2134,1200});
    assert(onScreen.x==544 && onScreen.y==12 && onScreen.w==800 && onScreen.h==120);
    assert(voice.plane().space.w==1067 && voice.plane().space.h==600);
    voice.remove(window);
    auto shortLine=paint(1067,600,false,false,120,6);
    auto refreshed=paint(640,480,true,false,120,6);
    assert(shortLine.space.w==refreshed.space.w && shortLine.space.h==refreshed.space.h);
    voice.remove(window);
    checkPuzzle(paint(640,480,true,false,120,420));
    voice.clear();
    checkPuzzle(paint(1067,600,false,false,120,420));
    assert(voice.remove(window) && !voice.plane().pixels);
    auto room=paint(1067,600,false,false,120,420);
    assert(room.space.w==1067 && room.space.h==600);
    voice.remove(window);
    checkPuzzle(paint(1067,600,false,true,333,480));
    voice.remove(window);
    assert(!paint(1067,600,false,false,300,540,CaptionMode::inspection).docked);
    auto bottom=paint(1067,600,false,false,300,540,CaptionMode::chapter);
    assert(bottom.docked && bottom.w==640 && bottom.h==80);
    assert(paint(640,480,true,false,300,540,CaptionMode::chapter).docked);
    voice.remove(window);
    assert(paint(640,480,true,false,120,420,CaptionMode::chapter).docked);
    assert(!paint(640,480,true,false,120,420,CaptionMode::puzzle).docked);
    voice.remove(window);

    // The same inspection may open from a room or a board. Repeated
    // animation paints must leave both the frame and the paragraph intact.
    for (auto space : {native::ViewSpace::original(),native::ViewSpace::centered(800,600),
                       native::ViewSpace::centered(1067,600),native::ViewSpace::centered(2400,600)}) {
        auto box=native::CaptionBox::inspection(space,580,3,15);
        assert(box.x==space.x+20 && box.y==space.y+390 && box.width==600 && box.height==80);
        at<int>(window,0x14)=box.x;
        at<int>(window,0x18)=box.y;
        at<int>(window,0x1c)=box.x+box.width-1;
        at<int>(window,0x20)=box.y+box.height-1;
        int w=space.x*2+640,h=space.y*2+480;
        std::vector<Pixel> pixels(w*h,0x123456);
        auto row=[&](int y){assert(y>=0 && y<h);return pixels.data()+y*w;};
        assert(voice.begin(window,w,h,space));
        assert(!voice.layout.docked && voice.x==box.x && voice.y==box.y);
        int px=voice.x+8,py=voice.y+46;
        voice.line(row,[&]{row(py)[px+579]=0xffffff;},px,py);
        assert(voice.plane().pixels[46*600+587]);
        assert(row(py)[px+579]==0x123456);
        voice.remove(window);
        SubtitleLayer film;
        for (int n=1;n<=4;++n) {
            film.clear();
            for (int i=0;i<n;++i)
                film.movieLine(w,h,n,i,row,[&](int x,int y) {
                    assert(x==space.x+30 && y>=h-70 && y<=h-25);
                    row(y)[x]=row(y)[x+579]=0xffffff;
                });
            assert(film.ink.size()==640*80);
            assert(std::count(film.ink.begin(),film.ink.end(),0xffffffffu)==2*n);
            assert(std::count(pixels.begin(),pixels.end(),0x123456u)==w*h);
        }
    }

    // R10.038. The room window was built on the adaptive interface.
    // The first caption can arrive after the password panel takes over.
    for (int roomWidth : {800,1067,1433,2400}) {
        int left=(roomWidth-520)/2;
        at<int>(window,0x14)=left;
        at<int>(window,0x18)=5;
        at<int>(window,0x1c)=left+519;
        at<int>(window,0x20)=109;
        auto board=native::ViewSpace::original();
        auto view=native::ViewSpace::adaptive(roomWidth,600);
        assert(voice.begin(window,640,480,board,CaptionMode::room));
        assert(voice.x==60 && voice.width==520 && voice.y==5);
        for (int line=0;line<2;++line) {
            int px=voice.x+8, py=voice.y+6+20*line;
            auto row=[&](int j){assert(j>=0 && j<480);return canvas.data()+j*1067;};
            voice.line(row,[&]{row(py)[px+503]=0xffffff;},px,py);
            assert(row(py)[px+503]==0x123456);
            assert(voice.plane().pixels[(6+20*line)*520+511]!=0);
        }
        assert(voice.begin(window,roomWidth,600,view,CaptionMode::room));
        assert(voice.layout.x==60 && voice.layout.space.w==640);
        voice.remove(window);
        assert(voice.begin(window,roomWidth,600,view,CaptionMode::room));
        assert(voice.layout.x==left);
        assert(voice.begin(window,640,480,board,CaptionMode::room));
        assert(voice.layout.x==left && voice.layout.space.w==unsigned(roomWidth));
        assert(voice.x+voice.width<=640);
        voice.remove(window);
    }
}
}

namespace planeTest {
struct Box { unsigned left,top,front,right,bottom,back; };
struct CanvasDamage { Box dirty{},visible{}; unsigned long long revision=0; };
#include "../render/compositor/plane-update.inl"

static void checkDamage()
{
    CanvasPlane plane;
    constexpr unsigned w=32, h=16;
    Pixel src[w*h]{}, gpu[w*h]{};
    for (unsigned i=0;i<800;++i) {
        bool room=i>=50, movie=i>=400 && i<500;
        if (i==1) src[3*w+11]=0xff00ff;
        if (i>2 && i%7) src[(i*117)%512]=i%3 ? transparent : 0x80abbacc;
        bool holes=std::find(src,src+w*h,transparent)!=src+w*h;
        bool alpha=movie || (room && holes);
        auto before=plane.damage.revision;
        bool showing=plane.update(src,w,h,room,movie);
        assert(showing==(room && holes));
        auto b=plane.damage.dirty;
        if (i==1) assert(b.left==11 && b.right==12 && b.top==3 && b.bottom==4);
        if (i==2) assert(plane.damage.revision==before);
        for (unsigned y=b.top;y<b.bottom;++y)
            for (unsigned x=b.left;x<b.right;++x) gpu[y*w+x]=plane.pixels[y*w+x];
        Box expected{w,h,0,0,0,1};
        for (unsigned j=0;j<w*h;++j) {
            assert(gpu[j]==(src[j]==transparent ? 0 : rgba(src[j],alpha)));
            if (!gpu[j]) continue;
            expected.left=std::min(expected.left,j%w);
            expected.right=std::max(expected.right,j%w+1);
            expected.top=std::min(expected.top,j/w);
            expected.bottom=std::max(expected.bottom,j/w+1);
        }
        auto v=plane.damage.visible;
        assert(v.left==expected.left && v.right==expected.right && v.top==expected.top && v.bottom==expected.bottom);
    }
}
}
static void checkPanels()
{
    for (int hz : {60,120,240}) for (bool closing : {false,true}) for (int edge : {0,17}) {
        panes::SlideClock slide{237,edge,17,closing};
        int prior=closing ? slide.length : edge;
        for (long long t=0;t<slide.duration();t+=1000000000/hz) {
            int pos=slide.extent(t);
            assert(pos>=edge && pos<=slide.length);
            assert(closing ? pos<=prior : pos>=prior);
            prior=pos;
        }
        assert(slide.finished(slide.extent(slide.duration())));
    }
    for (unsigned i=0;i<16;++i) {
        controlPaint::ControlState state{bool(i&8),bool(i&4)};
        assert(state.flags()==int((i&8 ? 4 : 0) | (i&4 ? 16 : 0)));
        assert(state.radioFrame(i&1,(i&2)!=0)==int(i&8 ? i&3 : i&7));
    }
}

static void checkResponseLabels()
{
    const char ask[] = "^1\0Ask about";
    const char offer[] = "^2\0Offer from inventory";
    const auto notebook = scriptChoice::decode(ask);
    const auto inventory = scriptChoice::decode(offer);
    assert(notebook.action == 1 && notebook.text == ask + 3);
    assert(inventory.action == 2 && inventory.text == offer + 3);
    for (auto label : {"End conversation", "", "^", "^1 text", "^x"}) {
        const auto plain = scriptChoice::decode(label);
        assert(plain.action == 0 && plain.text == label);
    }
}

int main()
{
    checkRoomPause();
    checkResponseLabels();
    boardTest::check();
    checkCanvasView();
    checkPresentation();
    speechTest::check();
    planeTest::checkDamage();
    checkPanels();
    checkSave();
    checkSplit();
    checkBlits();
    checkScan();
    checkCanvasSpan();
    checkCoverage();
    checkSubmission();
    checkProjection();
    checkClock();
    checkGlyphs();
    puts("Verified response labels, world submission, sprite coverage, board overlays, speech transitions, UI damage, panel timing, control states, save migration, region splits, keyed scans, face clipping, projection, sequence deadlines and in-place palette blending.");
}
