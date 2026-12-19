extern "C" const mesh::Edge *__fastcall NextCollisionEdge(P self, void *, const mesh::Edge *previous,
                                                          float distance)
{
    using namespace mesh;
    auto &list = at<EdgeList *>(self, 0x28)[at<int>(self, 0x2c)];
    auto points = at<mesh::Vertex *>(self, 12);
    float reach = distance + 0.6f;
    for (int i = previous ? int(previous - list.edges) + 1 : 0; i < list.count; ++i) {
        auto &edge = list.edges[i];
        auto &a = points[edge.first], &b = points[edge.last];
        if ((a.x < -0.6f && b.x < -0.6f) || (a.x > 0.6f && b.x > 0.6f) ||
            (a.z < 0 && b.z < 0) || (a.z > reach && b.z > reach)) continue;
        float area = float(double(a.z)*b.x - double(b.z)*a.x);
        if ((b.x < a.x ? -area : area) >= 0) return &edge;
    }
    return nullptr;
}

namespace mesh {
static float contact(P self, float distance, const Edge *edge, const mesh::Vertex *points)
{
    auto a = points[edge->first], b = points[edge->last];
    if (b.x < a.x) std::swap(a, b);
    auto inReach = [reach = distance + 0.6f](mesh::Vertex v) {
        return v.x >= -0.6f && v.x <= 0.6f && v.z >= 0 && v.z <= reach;
    };
    bool left = inReach(a), right = inReach(b);
    if (!left && !right) return SolveWallContact(self, nullptr, distance, edge);
    if (!left || (right && b.z < a.z)) std::swap(a, b);

    // Pick the nearest endpoint, then test whether the perpendicular
    // actually falls along the segment rather than beyond its end.
    float point[] = {a.x, a.y, a.z};
    double dx = double(b.x) - a.x, dz = double(b.z) - a.z;
    if ((a.x >= 0) == (b.x >= 0)) {
        float hit = LimitCornerMotion(self, nullptr, distance, point);
        if (dz * (double(hit) - a.z) - dx * a.x <= 0) return hit;
    } else if (-dx * a.x - dz * a.z <= 0) {
        return LimitCornerMotion(self, nullptr, distance, point);
    }
    return SolveWallContact(self, nullptr, distance, edge);
}
}

extern "C" mesh::Vertex *__fastcall SweepMotion(P self, void *, mesh::Vertex *out, mesh::Vertex origin,
                                                 mesh::Vertex move, mesh::Vertex *slide)
{
    using namespace mesh;
    float distance = float(std::sqrt(double(move.y)*move.y + double(move.z)*move.z + double(move.x)*move.x));
    *slide = {};
    if (!(distance >= 0.00001f)) {
        *out = {};
        return out;
    }
    mesh::Vertex direction{move.x / distance, move.y / distance, move.z / distance};
    auto world = at<mesh::Vertex *>(self, 8);
    auto points = at<mesh::Vertex *>(self, 12);
    // Work in horizontal coordinates with the motion along positive Z.
    for (int i = 0; i < at<int>(self, 4); ++i) {
        float x = world[i].x - origin.x, z = world[i].z - origin.z;
        points[i].x = float(double(z)*-direction.x + double(x)*direction.z);
        points[i].z = float(double(z)*direction.z + double(x)*direction.x);
    }
    auto &tangent = at<mesh::Vertex>(self, 0x10);
    tangent = {};
    float best = distance;
    auto lists = at<EdgeList *>(self, 0x28);
    int &index = at<int>(self, 0x2c);
    for (index = 0; index < at<int>(self, 0x24); ++index) {
        auto &list = lists[index];
        if (!list.reserved) continue;
        if (list.reserved == ~0u) {
            if (!OutsideEdgeList(reinterpret_cast<const RelativeMesh *>(self), nullptr, &list)) continue;
            list.reserved = 1;
        }
        const Edge *edge = nullptr;
        while ((edge = NextCollisionEdge(self, nullptr, edge, best))) {
            float hit = contact(self, distance, edge, points);
            if (hit < best) {
                best = hit;
                slide->x = float(double(tangent.x)*direction.z + double(tangent.z)*direction.x);
                slide->z = float(double(tangent.z)*direction.z - double(tangent.x)*direction.x);
            }
        }
    }
    *out = {direction.x * best, direction.y * best, direction.z * best};
    return out;
}
