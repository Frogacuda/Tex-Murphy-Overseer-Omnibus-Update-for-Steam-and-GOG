#pragma once
#include "../maps.h"

namespace native {
struct Vertex
{
    float x, y, z, rhw;
    Pixel color, spec;
    float u, v;
};
static_assert(sizeof(Vertex) == 32);
struct Batch
{
    unsigned slot, first, count;
    bool bounded;
};
// Own the last draw for device recovery. Write into reusable storage so
// the common triangle and quad paths need only one capacity check per face.
struct Submission {
    std::vector<Vertex> points;
    std::vector<Batch> batches;
    unsigned vertices = 0;

    void clear() {
        batches.clear();
        vertices = 0;
    }
    void append(const Vertex *src, unsigned n, unsigned slot, bool keyed) {
        if (n < 3 || n > 4096) return;
        bool bounded = keyed && std::all_of(src,src+n,[](const Vertex &v) {
            return v.u >= -0.0001f && v.u <= 1.0001f && v.v >= -0.0001f && v.v <= 1.0001f;
        });
        unsigned added = 3*(n-2);
        require(added <= UINT32_MAX/sizeof(Vertex)-vertices, "room vertex buffer too large");
        if (vertices + added > points.size())
            points.resize(std::max<size_t>(vertices+added,points.size()*3/2+256));
        if (batches.empty() || batches.back().slot != slot || batches.back().bounded != bounded)
            batches.push_back({slot,vertices,0,bounded});
        auto out = points.data()+vertices;
        out[0] = src[0];
        out[1] = src[1];
        out[2] = src[2];
        for (unsigned i=3; i<n; ++i) {
            out += 3;
            out[0] = src[0];
            out[1] = src[i-1];
            out[2] = src[i];
        }
        vertices += added;
        batches.back().count += added;
    }
    void write(Vertex *out) const noexcept {
        std::memcpy(out,points.data(),sizeof(Vertex)*vertices);
    }
};
}
