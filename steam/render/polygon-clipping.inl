namespace pose {
struct ClipVertex {
    float x, y, z, w, u, v, distance[5];
    unsigned mask;
};
static_assert(sizeof(ClipVertex) == 48);
}

extern "C" P __fastcall InitViewVolume(P self, void *)
{
    using pose::ClipVertex;
    for (int i = 0; i < 11; ++i) views::invoke(0x511a70, self + 32 + 64*i);
    at<int>(self, 0x3d0) = 0;
    at<float>(self, 12) = 0.75f;
    at<float>(self, 4) = 1;
    at<float>(self, 0) = 1.0472f;
    at<float>(self, 16) = 640;
    at<float>(self, 20) = -640;
    at<float>(self, 24) = 320;
    at<float>(self, 28) = 240;
    SetProjectionPlanes(self, nullptr);
    for (int i : {0x384, 0x388, 0x38c, 0x390, 0x394, 0x3a0, 0x3a4}) at<int>(self, i) = 0;
    at<float>(self, 0x3b0) = 300;
    at<P>(self, 0x3b4) = views::allocate(0xa0280);
    at<P>(self, 0x3b8) = views::allocate(0x1900);
    for (int i : {0x3bc, 0x3c0, 0x3c8}) at<P>(self, i) = views::allocate(0x6590);
    constexpr int capacity = 16000;
    auto vertices = reinterpret_cast<ClipVertex *>(views::allocate(capacity * sizeof(ClipVertex)));
    if (vertices) {
        for (int i = 0; i < capacity; ++i) vertices[i].w = 1;
    }
    at<ClipVertex *>(self, 0x3cc) = vertices;
    return self;
}

extern "C" int __fastcall ClipViewPolygon(P self, void *, pose::ClipVertex **result,
                                          const pose::ClipVertex *vertices, const short *size,
                                          const short *indices)
{
    using pose::ClipVertex;
    auto planes = reinterpret_cast<const pose::Plane *>(self + 0x330);
    constexpr int capacity = (0x596688 - 0x595308) / sizeof(ClipVertex);
    auto src = game<ClipVertex *>(0x596688);
    auto dst = game<ClipVertex *>(0x595308);
    *result = src;
    int count = *size;
    if (count <= 0 || count > capacity) return 0;
    unsigned pending = 0;
    for (int i = 0; i < count; ++i) {
        src[i] = vertices[indices[i]];
        pending |= src[i].mask;
    }
    // Clip near first, then the two vertical limits, then the horizontal
    // limits. Retain the same order of vertices and UV interpolation.
    for (int plane : {4, 0, 1, 3, 2}) {
        unsigned bit = 1u << plane;
        if (!(pending & bit)) continue;
        int written = 0;
        pending = 0;
        for (int i = 0; i < count; ++i) {
            auto &a = src[i], &b = src[(i + 1) % count];
            if (!(a.mask & bit)) {
                if (written == capacity) return 0;
                dst[written++] = a;
                pending |= a.mask;
            }
            if (!((a.mask ^ b.mask) & bit)) continue;
            if (written == capacity) return 0;
            ClipVertex &p = dst[written++];
            double from = a.distance[plane];
            float t = float((planes[plane].distance - from) / (b.distance[plane] - from));
            auto lerp = [t](float l, float r) { return float(l + (double(r) - l)*t); };
            p.x = lerp(a.x, b.x);
            p.y = lerp(a.y, b.y);
            p.z = lerp(a.z, b.z);
            p.u = lerp(a.u, b.u);
            p.v = lerp(a.v, b.v);
            // An intersection with one side cannot cross the opposite
            // side. Only outstanding plane tests need to be carried on.
            p.mask = (a.mask | b.mask) & (plane == 4 ? 15u : plane < 2 ? 12u : 0u);
            int first = plane == 4 ? 0 : plane + 1;
            int limit = plane == 3 ? 3 : plane == 2 ? 0 : 4;
            if (plane == 3) first = 2;
            for (int j = first; j < limit; ++j) {
                auto &n = planes[j];
                p.distance[j] = float(double(n.y)*p.y + double(n.z)*p.z + double(n.x)*p.x);
                if (p.distance[j] >= n.distance) p.mask &= ~(1u << j);
            }
            pending |= p.mask;
        }
        std::swap(src, dst);
        count = written;
        if (!pending) break;
    }
    *result = src;
    return count;
}
