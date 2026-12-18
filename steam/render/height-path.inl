namespace mesh {
// A run begins with a header holding the step count and starting height.
// Each following record describes a crossing and the height beyond it.
struct Step { Segment edge; float length, height; };
struct HeightPath {
    int active, runs, index, count;
    Step *first, *next;
    Vertex from, to;
    Wall crossing() const { return Wall{{}, from, to}; }
};
static_assert(sizeof(Step) == 24 && offsetof(HeightPath, from) == 24);
}

extern "C" float __fastcall TrackFloorHeight(mesh::HeightPath *path, void *)
{
    auto wall = path->crossing();
    auto next = path->next;
    int start = path->index;
    while (path->index < path->count && CrossingDistance(&wall, nullptr, &next->edge) > 0) {
        ++path->index;
        ++next;
    }
    if (path->index == start) {
        while (path->index > 0 && CrossingDistance(&wall, nullptr, &next[-1].edge) < 0) {
            --path->index;
            --next;
        }
        if (path->index <= 0) {
            path->active = 0;
            return next[-1].height;
        }
    } else if (path->index >= path->count) {
        path->active = 0;
        return next[-1].height;
    }
    path->next = next;
    auto &step = next[-1];
    auto &e = step.edge;
    auto &p = path->to;
    float x0 = e.x0 - p.x, z0 = e.z0 - p.z, x1 = e.x1 - p.x;
    double offset = ((double(e.z1) - p.z)*x0 - double(x1)*z0) / step.length;
    if (offset >= 0.4f) return step.height;
    float base = next[-2].height;
    return float(base + (double(step.height) - base) * float(offset) / 0.4f);
}

extern "C" float __fastcall MoveAcrossSteps(mesh::HeightPath *path, void *, float *floor, float *eye,
                                             float *target, mesh::Vertex from, mesh::Vertex to)
{
    path->from = from;
    path->to = to;
    auto wall = path->crossing();
    float height = path->active ? TrackFloorHeight(path, nullptr) : *floor;
    if (!path->active) {
        auto run = path->first;
        for (int i = 0; i < path->runs; ++i, run += path->count + 1) {
            path->count = int(run->length);
            if (path->count <= 0) break;
            auto end = run + path->count;
            if (std::abs(double(run->height) - *floor) < 1) {
                if (!(IntersectDistance(&wall, nullptr, &run[1].edge) > 0)) continue;
                path->index = 0;
                path->next = run + 1;
            } else {
                if (!(std::abs(double(end->height) - *floor) < 1 &&
                      IntersectDistance(&wall, nullptr, &end->edge) < 0)) continue;
                path->index = path->count;
                path->next = end + 1;
            }
            path->active = 1;
            height = TrackFloorHeight(path, nullptr);
            break;
        }
    }
    if (height == *floor) return 0;
    double delta = double(height) - *floor;
    *eye = float(*eye + delta);
    *target += float(delta);
    *floor = height;
    return float(delta);
}
