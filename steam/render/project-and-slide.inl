extern "C" float __fastcall SolveWallContact(P self, void *, float distance, const mesh::Edge *edge)
{
    auto points = at<const mesh::Vertex *>(self, 12);
    auto a = points[edge->first], b = points[edge->last];
    if (b.x < a.x) std::swap(a, b);
    double span = double(b.x) - a.x;
    if (!(span >= 0.004f)) return distance;
    float dx = float(span), dz = b.z - a.z;
    float nearZ = a.z - distance, farZ = b.z - distance;
    double gap = (double(b.x) * nearZ - double(a.x) * farZ) / edge->length;
    if (!(gap < 0.6f)) return distance;
    // Stop just outside the wall and project the leftover motion onto it.
    float hit = float(distance - (double(0.60001f) - float(gap)) * edge->length / dx);
    double slide = (double(distance) - hit) * dz / edge->length;
    at<float>(self, 0x10) = float(slide * dx / edge->length);
    at<float>(self, 0x18) = float(double(dz) * float(slide) / edge->length);
    return hit;
}
