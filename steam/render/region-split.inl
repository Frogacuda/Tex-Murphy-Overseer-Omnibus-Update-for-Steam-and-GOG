namespace regions {
struct Face {
    short count;
    unsigned short first;
    unsigned planeAndTexture, flags;
};
struct UV { float u, v; };
static_assert(sizeof(Face) == 12);

extern "C" void __fastcall SplitSceneFace(P tree, void *, Face *face, const pose::Plane *plane,
                                          Face **front, Face **back)
{
    int n = face->count;
    auto points = at<mesh::Vertex *>(tree, 0x38);
    auto indices = at<unsigned short *>(tree, 0x44);
    auto uv = at<UV *>(tree, 0x50);
    int &pointCount = at<int>(tree, 0x34);
    int &indexCount = at<int>(tree, 0x40);
    int &uvCount = at<int>(tree, 0x4c);
    // The file format uses smaller convex polygons. Keep oversized input
    // intact on one side instead of exceeding the temporary buffers.
    constexpr int limit = 100;
    if (n <= 0 || n > limit) { *front = face; *back = nullptr; return; }
    float distances[limit], residual = 0;
    int side[limit], sizes[3]{}, crossings = 0;
    for (int i = 0; i < n; ++i) {
        const auto &v = points[indices[face->first+i]];
        double d = double(v.x)*plane->x + double(v.y)*plane->y + double(v.z)*plane->z - plane->distance;
        distances[i] = float(d);
        side[i] = std::abs(d) < 0.05f ? 2 : int(d < 0);
        if (side[i] == 2) residual = float(residual+d);
        ++sizes[side[i]];
    }
    if (!sizes[0] || !sizes[1]) {
        bool negative = sizes[1] || (!sizes[0] && std::signbit(residual));
        *front = negative ? nullptr : face;
        *back = negative ? face : nullptr;
        return;
    }
    for (int i = 0; i < n; ++i)
        if ((side[i]^side[(i+1)%n]) == 1) ++crossings;
    sizes[0] += sizes[2]+crossings;
    sizes[1] += sizes[2]+crossings;
    // Store the larger piece first, as the tree's insertion order depends on
    // these offsets. Only reuse the input span if the other piece fits.
    int smaller = sizes[0] <= sizes[1] ? 0 : 1;
    int large = 1-smaller;
    bool reuse = sizes[smaller] <= n;
    int needed = sizes[large] + (reuse ? 0 : sizes[smaller]);
    if (pointCount+crossings > at<int>(tree, 0x30) ||
        indexCount+needed > at<int>(tree, 0x3c) || uvCount+needed > at<int>(tree, 0x48)) {
        *front = face;
        *back = nullptr;
        return;
    }
    Face *pieces[] = {*front, *back};
    *pieces[0] = *pieces[1] = *face;
    pieces[large]->first = static_cast<unsigned short>(indexCount);
    if (!reuse) pieces[smaller]->first = static_cast<unsigned short>(indexCount+sizes[large]);
    pieces[0]->count = short(sizes[0]);
    pieces[1]->count = short(sizes[1]);
    unsigned short savedIndices[limit];
    UV savedUV[limit];
    int cursor[2]{};
    auto emit = [&](int which, unsigned short index, UV coords) {
        int pos = cursor[which]++;
        if (reuse && which == smaller) {
            savedIndices[pos] = index;
            savedUV[pos] = coords;
        } else {
            int dest = pieces[which]->first + pos;
            indices[dest] = index;
            uv[dest] = coords;
        }
    };
    for (int i = 0; i < n; ++i) {
        int j = (i+1)%n, a = face->first+i, b = face->first+j;
        if (side[i] != 1) emit(0, indices[a], uv[a]);
        if (side[i] != 0) emit(1, indices[a], uv[a]);
        if ((side[i]^side[j]) != 1) continue;
        float t = float(distances[i]/(double(distances[i])-distances[j]));
        auto p = points[indices[a]], q = points[indices[b]];
        points[pointCount] = {p.x+(q.x-p.x)*t, p.y+(q.y-p.y)*t, p.z+(q.z-p.z)*t};
        UV coords{float(uv[a].u+(double(uv[b].u)-uv[a].u)*t),
                  float(uv[a].v+(double(uv[b].v)-uv[a].v)*t)};
        emit(0, static_cast<unsigned short>(pointCount), coords);
        emit(1, static_cast<unsigned short>(pointCount), coords);
        ++pointCount;
    }
    if (reuse) {
        memcpy(indices+face->first, savedIndices, sizeof(*indices)*sizes[smaller]);
        memcpy(uv+face->first, savedUV, sizeof(UV)*sizes[smaller]);
    }
    indexCount += needed;
    uvCount += needed;
}
}
