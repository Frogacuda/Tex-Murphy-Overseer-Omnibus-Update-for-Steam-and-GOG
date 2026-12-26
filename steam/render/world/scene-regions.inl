namespace regions {
using mesh::Vertex;

// Anasazi corridor. Apply only to the shipped mesh, before clipping or
// splitting creates additional vertices. The two views share the panorama.
static void repairCorridor(P tree)
{
    if (at<int>(tree,0) != 6765 || at<int>(tree,8) != 24300 ||
        at<int>(tree,16) != 24300 || at<int>(tree,32) != 6717) return;
    auto uv = at<float *>(tree, 0x14);
    auto faces = at<SceneFace *>(tree, 0x24);
    for (int i = 0; i < at<int>(tree, 0x20); ++i) {
        auto &face = faces[i];
        // Only the upright panels. The floor reuses the same image.
        int plane = face.plane & 0x7fff;
        if ((face.material != corridor::left && face.material != corridor::right) ||
            (plane != 9 && plane != 17)) continue;
        if (face.first + face.count > at<int>(tree, 0x10)) continue;
        face.mode = SceneFace::panorama;
        for (int j = face.first; j < face.first + face.count; ++j)
            corridor::mapPanel(face.material, uv[2*j], uv[2*j+1]);
    }
}

extern "C" P __fastcall LoadRegionTree(P tree, void *, const char *path)
{
    const char *name = strrchr(path, '\\');
    char fallback[MAX_PATH]{};
    std::snprintf(fallback, sizeof(fallback), "%s\\%s", game<const char *>(0x53e878), name ? name+1 : path);
    sceneFiles::File file(path, fallback);
    memset(tree, 0, 0x70);
    constexpr unsigned header = 56;
    if (file.size < header) return tree;
    unsigned size = at<unsigned>(file.bytes, 4);
    if (size < header || size > file.size) return tree;
    constexpr unsigned stride[] = {12, 2, 8, 20, 12, 36};
    for (int i = 0; i < 6; ++i) {
        unsigned start = at<unsigned>(file.bytes, 8 + 8*i);
        unsigned bytes = at<unsigned>(file.bytes, 12 + 8*i);
        if (bytes && (start < header || start > size || bytes > size-start)) return tree;
    }
    for (int i = 0; i < 6; ++i) {
        unsigned start = at<unsigned>(file.bytes, 8 + 8*i);
        unsigned bytes = at<unsigned>(file.bytes, 12 + 8*i);
        at<unsigned>(tree, 8*i) = bytes / stride[i];
        if (bytes) at<P>(tree, 8*i + 4) = file.bytes + start;
    }
    // Both skins of the cradle frame face the same way. The base shares
    // object 25 but uses a different material. Only tag the in-memory BSP.
    const char *leaf = name ? name + 1 : path;
    if (const char *slash = strrchr(leaf, '/')) leaf = slash + 1;
    if (!_stricmp(leaf, "R09.BSP")) repairCorridor(tree);
    if (!_stricmp(leaf, "R01.BSP")) {
        auto faces = at<SceneFace *>(tree, 0x24);
        for (int i = 0; i < at<int>(tree, 0x20); ++i)
            if (faces[i].object == 25 && faces[i].material == 62)
                faces[i].mode = SceneFace::twoSided;
    }
    at<P>(tree, 0x6c) = file.take();
    return tree;
}

extern "C" void __fastcall VisitRegionTree(P tree, void *, int id, int testBounds)
{
    P node = at<P>(tree, 0x2c) + 36*id;
    if (testBounds) {
        int result = ClassifySceneBounds(tree, nullptr, at<Vertex>(node, 12), at<Vertex>(node, 24));
        if (!result) return;
        testBounds = result != 1;
    }
    auto visit = [tree, testBounds](short child) {
        if (child > 0) VisitRegionTree(tree, nullptr, child, testBounds);
        else if (child < 0) VisitVisibleFaces(tree, nullptr, child);
    };
    const auto &plane = at<pose::Plane>(at<P>(tree, 0x1c), 20*at<short>(node, 0));
    const auto &eye = at<Vertex>(tree, 0x70);
    double side = double(eye.z)*plane.z + double(eye.x)*plane.x + double(eye.y)*plane.y - plane.distance;
    bool behind = side < 0;
    visit(at<short>(node, behind ? 2 : 4));
    const bool edgeOn = std::abs(float(side)) <= 0.001f;
    auto faces = at<SceneFace *>(tree, 0x24);
    int first = at<int>(node, 8);
    for (int i = 0; i < at<short>(node, 6); ++i) {
        const auto &source = faces[first+i];
        bool culled = edgeOn || (source.plane < 0) != behind;
        if (culled && source.mode != SceneFace::twoSided) continue;
        unsigned index = source.object & 0x7fff;
        unsigned *mask = at<unsigned *>(at<P>(tree, 0x88), 8);
        if (!(mask[index/32] & (1u << (index%32)))) continue;
        auto &cursor = at<SceneFace *>(tree, 0x84);
        *cursor = source;
        if (culled) cursor->mode = SceneFace::drawOnly;
        ++cursor;
    }
    visit(at<short>(node, behind ? 4 : 2));
}

extern "C" void __fastcall ComputeFacePlane(P tree, void *, P face, P out)
{
    auto &p = at<pose::Plane>(out, 0);
    p = {};
    at<int>(out, 16) = 6;
    int count = at<short>(face, 0);
    if (count <= 0) return;
    auto indices = at<short *>(tree, 0x44) + at<unsigned short>(face, 2);
    auto points = at<Vertex *>(tree, 0x38);
    Vertex a = points[indices[count-1]];
    for (int i = 0; i < count; ++i) {
        Vertex b = points[indices[i]];
        double dx = double(b.x) - a.x, dzSum = double(b.z) + a.z;
        p.x = float(p.x - dzSum*(double(b.y)-a.y));
        p.y = float(p.y + dzSum*dx);
        p.z = float(p.z - (double(b.y)+a.y)*dx);
        a = b;
    }
    float length = float(std::sqrt(double(p.y)*p.y + double(p.z)*p.z + double(p.x)*p.x));
    if (length) {
        p.x /= length;
        p.y /= length;
        p.z /= length;
    }
    p.distance = float(double(p.z)*a.z + double(p.y)*a.y + double(p.x)*a.x);
}

extern "C" void __fastcall InsertSceneMesh(P tree, void *, Vertex *eye, P object)
{
    int &vertices = at<int>(tree, 0x34), &indices = at<int>(tree, 0x40);
    int &uv = at<int>(tree, 0x4c), &planes = at<int>(tree, 0x58);
    pose::Matrix billboard{}, *matrix;
    if ((object[0x18] & 6) == 4) {
        auto center = at<Vertex>(object, 0x1c);
        float x = center.x - eye->x, z = center.z - eye->z;
        float length = float(std::sqrt(double(x)*x + double(z)*z));
        P transform = reinterpret_cast<P>(&billboard);
        views::invoke(0x511a70, transform);
        if (length) {
            Vertex origin{-center.x, -center.y, -center.z};
            views::invoke(0x5123c6, transform, &origin);
            views::invoke(0x512610, transform, x/length, z/length);
            views::invoke(0x5123c6, transform, &center);
        }
        matrix = &billboard;
    } else {
        // Keep the tree limits used to trim moving geometry on the next tick.
        at<int>(object, 0x94) = vertices;
        at<int>(object, 0x98) = indices;
        at<int>(object, 0x9c) = uv;
        at<int>(object, 0xa0) = at<int>(tree, 0x64);
        at<int>(object, 0xa4) = planes;
        matrix = SpatialTransform(object, nullptr);
    }
    auto transformPoint = game<void(__cdecl *)(Vertex *, const Vertex *, const pose::Matrix &)>(0x516537);
    int base = vertices;
    for (int i = 0; i < at<int>(object, 0); ++i)
        transformPoint(at<Vertex *>(tree, 0x38) + vertices++, at<Vertex *>(object, 4) + i, *matrix);
    P input = at<P>(object, 0x14);
    for (int i = 0; i < at<int>(object, 0x10); ++i, input += 12) {
        unsigned char face[12];
        memcpy(face, input, 12);
        at<unsigned>(face, 8) |= 0x8000;
        int first = at<unsigned short>(input, 2);
        at<unsigned short>(face, 2) = static_cast<unsigned short>(indices);
        for (int j = 0; j < at<short>(input, 0); ++j) {
            at<short *>(tree, 0x44)[indices++] = short(base + at<short *>(object, 0xc)[first+j]);
            memcpy(at<P>(tree, 0x50)+8*uv++, at<P>(object, 8)+8*(first+j), 8);
        }
        at<short>(face, 4) = short(planes);
        ComputeFacePlane(tree, nullptr, face, at<P>(tree, 0x5c) + 20*planes++);
        views::invoke(0x515eb7, tree, 0, face);
    }
}
}

namespace regions {
extern "C" void __fastcall InitSceneRegions(P scene, void *, const char *path)
{
    P tree = at<P>(scene, 0xcc) = views::allocate(0x8c);
    if (!tree) return;
    LoadRegionTree(tree, nullptr, path);
    at<int>(scene, 0xd0) = at<int>(tree, 0);
    at<P>(scene, 0xd4) = at<P>(tree, 4);
    if (!at<P>(tree, 4) || !at<P>(tree, 0x2c)) return;
    at<P>(scene, 0xd8) = at<P>(tree, 0x14);
    at<P>(scene, 0xdc) = at<P>(tree, 0xc);
    at<int>(scene, 0xe0) = at<int>(tree, 0x20);
    at<int>(scene, 0xe8) = 0;
    int fixed = at<int>(scene, 0x48), moving = at<int>(scene, 0x4c);
    int faces = at<int>(scene, 0x54);
    int corners = 8*faces + 4*at<int>(scene, 0x58);
    auto table = [tree](int offset, int capacity, int stride) {
        at<int>(tree, offset) = capacity;
        at<P>(tree, offset+8) = views::allocate(capacity*stride);
    };
    table(0x30, 8*at<int>(scene, 0x50), 12);
    table(0x3c, corners, 2);
    table(0x48, corners, 8);
    table(0x54, faces + 4*fixed, 20);
    table(0x60, 5*faces, 18);
    at<P>(scene, 0x114) = at<P>(scene, 0xe4) = views::allocate(12*(at<int>(scene, 0xe0)+5*faces));
    auto tracks = reinterpret_cast<P *>(views::allocate((fixed+moving)*8));
    at<P *>(scene, 0x120) = tracks;
    at<P *>(scene, 0x124) = tracks ? tracks+fixed+moving : nullptr;
    at<int>(scene, 0x118) = at<int>(scene, 0x11c) = 0;
    if (tracks)
        for (int i = 0; i < moving; ++i) tracks[i] = at<P>(scene, 0x90)+44*i;
    P root = at<P>(tree, 0x2c);
    double dx = at<float>(root, 24)-at<float>(root, 12);
    double dz = at<float>(root, 32)-at<float>(root, 20);
    at<float>(scene, 0xc8) = float(std::min(2500.0, std::sqrt(dx*dx+dz*dz)));
}
}
