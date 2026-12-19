#include <cassert>
#include <initializer_list>
#include <cstdio>
#include "../render/sequence-clock.h"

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
    points[0].z = 0;
    projection::ProjectDepthFaces(camera, nullptr, data, 1, face);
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
#include "../render/canvas/canvas-span.inl"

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
namespace gameEntry { constexpr int endDialog=0; }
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

namespace planeTest {
constexpr Pixel transparent = 0x00111012;
struct Box { unsigned left,top,front,right,bottom,back; };
struct CanvasDamage { Box dirty{},visible{}; unsigned long long revision=0; };
#include "../render/compositor/rgba.inl"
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

int main()
{
    boardTest::check();
    planeTest::checkDamage();
    checkPanels();
    checkSave();
    checkSplit();
    checkBlits();
    checkScan();
    checkCanvasSpan();
    checkProjection();
    checkClock();
    checkGlyphs();
    puts("Verified board overlays, UI damage, panel timing, control states, save migration, region splits, keyed scans, face clipping, projection, sequence deadlines and in-place palette blending.");
}
