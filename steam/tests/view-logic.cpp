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
    unsigned position = 0;
    raster::copyKeyed(src, dst, 3, 0xfc00fc, 0, 0x80000000, position);
    assert(position == 0x80000000 && src == pixels+1 && dst == target+3);
    raster::copyKeyed(src, dst, 5, 0xfc00fc, 0, 0x80000000, position);
    unsigned expected[] = {1,2,17,17,18,18,7,8};
    assert(!memcmp(expected, target, sizeof(target)));
    assert(position == 0 && src == pixels+4 && dst == target+8);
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

int main()
{
    checkSave();
    checkSplit();
    checkScan();
    checkCanvasSpan();
    checkProjection();
    checkClock();
    checkGlyphs();
    puts("Verified save migration, region splits, keyed scans, face clipping, projection, sequence deadlines and in-place palette blending.");
}
