namespace mesh
{
struct Vertex { float x, y, z; };
struct RelativeMesh { unsigned reserved[3]; const Vertex *points; };
struct Edge { unsigned first, last; float length; };
struct EdgeList { unsigned reserved; int count; const Edge *edges; };
struct Segment { float x0, z0, x1, z1; };
struct Wall { unsigned reserved[6]; Vertex first, last; };

// Keep the first three stored differences at single precision. The
// fourth is still on the x87 stack when multiplied in the game.
static float side(float x0, float z0, float x1, float z1, float x, float z)
{
    const float dx0 = x0 - x, dz0 = z0 - z, dx1 = x1 - x;
    return float((double(z1) - z) * dx0 - double(dx1) * dz0);
}

static bool opposite(float first, float last)
{
    // A negative zero at an endpoint participates in the sign test.
    return std::signbit(first) != std::signbit(last);
}
}

extern "C" int __fastcall OutsideEdgeList(const mesh::RelativeMesh *mesh, void *,
                                          const mesh::EdgeList *list)
{
    for (int i = 0; i < list->count; ++i)
    {
        const auto &edge = list->edges[i];
        const auto &a = mesh->points[edge.first];
        const auto &b = mesh->points[edge.last];
        const double distance = (double(b.x) * a.z - double(b.z) * a.x) / edge.length;
        // Unordered comparisons follow the same path as outside edges.
        if (!(distance >= -0.6f)) return 1;
    }
    return 0;
}

extern "C" float __fastcall CrossingDistance(const mesh::Wall *wall, void *,
                                             const mesh::Segment *path)
{
    const auto &a = wall->first;
    const auto &b = wall->last;
    float first = mesh::side(path->x0, path->z0, path->x1, path->z1, a.x, a.z);
    float last = mesh::side(path->x0, path->z0, path->x1, path->z1, b.x, b.z);
    return mesh::opposite(first, last) ? last : 0.0f;
}

extern "C" float __fastcall IntersectDistance(const mesh::Wall *wall, void *,
                                              const mesh::Segment *path)
{
    const auto &a = wall->first;
    const auto &b = wall->last;
    float last = mesh::side(b.x, b.z, a.x, a.z, path->x1, path->z1);
    float first = mesh::side(b.x, b.z, a.x, a.z, path->x0, path->z0);
    return mesh::opposite(last, first) ? CrossingDistance(wall, nullptr, path) : 0.0f;
}
