#include "texture-address.h"
namespace projection {
using pose::ClipVertex;

static void emit(P camera, ClipVertex *vertices, const short *indices, int count, bool depth, unsigned repeatMask)
{
    int &next = at<int>(camera, 0x384);
    P projected = at<P>(camera, 0x3b4);
    for (int i = 0; i < count; ++i) {
        const auto &vertex = vertices[indices ? indices[i] : i];
        P out = projected + 32 * next++;
        double inverseZ = 1.0 / vertex.z;
        float scale = float(inverseZ * at<float>(camera, 0x380));
        at<float>(out, 0) = float(double(vertex.x)*at<float>(camera, 0x10)*scale + at<float>(camera, 0x18));
        at<float>(out, 4) = float(double(vertex.y)*at<float>(camera, 0x14)*scale + at<float>(camera, 0x1c));
        at<float>(out, 12) = float(inverseZ);
        at<unsigned>(out, 16) = depth ? 0xffffffffu : 0;
        if (depth) {
            if (!indices && vertex.z > at<float>(camera, 0x3a4)) at<float>(camera, 0x3a4) = vertex.z;
            at<float>(out, 8) = float((double(at<float>(camera, 0x3ac))-float(inverseZ))*at<float>(camera, 0x3a8));
        }
        // The old specular word is unused by the shader. Keep the authored
        // addressing here so clipping a repeat out of view cannot change it.
        at<unsigned>(out, 20) = repeatMask;
        at<float>(out, 24) = vertex.u;
        at<float>(out, 28) = vertex.v;
    }
    if (depth) ++at<int>(camera, 0x388);
}

static void project(P camera, P meshData, int faces, P face, bool depth)
{
    if (depth) at<float>(camera, 0x3a4) = 0;
    auto matrix = reinterpret_cast<const pose::Matrix *>(camera + 0x20);
    auto planes = reinterpret_cast<const pose::Plane *>(camera + 0x330);
    auto points = at<ClipVertex *>(camera, 0x3cc);
    int primary = at<int>(meshData, 0);
    int secondary = at<int>(meshData, 0x34);
    if (unsigned(primary) > 16000 || unsigned(secondary) > 16000u - primary) return;
    TransformClipPoints(reinterpret_cast<P>(points), at<mesh::Vertex *>(meshData, 4), primary, matrix, planes);
    if (secondary > 0)
        TransformClipPoints(reinterpret_cast<P>(points + primary), at<mesh::Vertex *>(meshData, 0x38),
                            secondary, matrix, planes);

    for (int i = 0; i < faces; ++i, face += 12) {
        bool alternate = (face[9] & 0x80) != 0;
        if (alternate && secondary <= 0) continue;
        ClipVertex *vertices = alternate ? points + primary : points;
        int count = at<short>(face, 0), first = at<unsigned short>(face, 2);
        const short *indices = at<short *>(meshData, alternate ? 0x44 : 0xc) + first;
        const float *uv = at<float *>(meshData, alternate ? 0x50 : 0x14) + 2*first;
        unsigned common = 0xff, combined = 0, repeatMask = 0;
        for (int j = 0; j < count; ++j) {
            if (unsigned(indices[j]) >= unsigned(alternate ? secondary : primary)) {
                common = 0xff;
                break;
            }
            auto &point = vertices[indices[j]];
            point.u = uv[j*2];
            point.v = uv[j*2+1];
            repeatMask |= native::repeatAxes(point.u, point.v);
            common &= point.mask;
            combined |= point.mask;
        }
        if (common || count < 3) continue;
        if (combined) {
            ClipVertex *clipped = nullptr;
            count = ClipViewPolygon(camera, nullptr, &clipped, vertices,
                                    reinterpret_cast<const short *>(face), indices);
            if (count < 3) continue;
            vertices = clipped;
            indices = nullptr;
        }
        // Hit testing consumes the same face ordering and spans as rendering.
        int &slot = at<int>(camera, 0x3c4);
        int start = at<int>(camera, 0x384);
        if (unsigned(slot) >= 0x6590/4 || unsigned(start) > 0xa0280/32 ||
            count > 0xa0280/32-start) return;
        at<int *>(camera, 0x3bc)[slot] = at<int>(camera, 0x384);
        at<int *>(camera, 0x3c0)[slot] = count;
        at<P *>(camera, 0x3c8)[slot] = face;
        emit(camera, vertices, indices, count, depth, repeatMask);
        ++slot;
    }
}

extern "C" void __fastcall ProjectDepthFaces(P self, void *, P data, int count, P faces)
{
    project(self, data, count, faces, true);
}
extern "C" void __fastcall ProjectFlatFaces(P self, void *, P data, int count, P faces)
{
    project(self, data, count, faces, false);
}
}
