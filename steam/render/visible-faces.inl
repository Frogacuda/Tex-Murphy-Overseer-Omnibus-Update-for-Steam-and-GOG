extern "C" void __fastcall VisitVisibleFaces(P self, void *, int index)
{
    P node = at<P>(self, 0x68) + (index & 0x7fff) * 18;
    P plane = at<P>(self, 0x5c) + at<short>(node, 10) * 20;
    auto &normal = at<pose::Plane>(plane, 0);
    auto &eye = at<mesh::Vertex>(self, 0x70);
    double side = double(eye.y)*normal.y + double(eye.z)*normal.z +
                  double(eye.x)*normal.x - normal.distance;
    int first = at<short>(node, 0), second = at<short>(node, 2);
    if (side < 0) {
        if (first) VisitVisibleFaces(self, nullptr, first);
        if (second) VisitVisibleFaces(self, nullptr, second);
        return;
    }
    if (second) VisitVisibleFaces(self, nullptr, second);
    if (float(side) > 0.001f) {
        unsigned face = at<unsigned>(node, 14) & 0x7fff;
        auto mask = at<unsigned *>(at<P>(self, 0x88), 8);
        if (mask[face / 32] & (1u << (face % 32))) {
            P &cursor = at<P>(self, 0x84);
            memcpy(cursor, node + 6, 12);
            cursor += 12;
        }
    }
    if (first) VisitVisibleFaces(self, nullptr, first);
}

static void TransformClipPoints(P out, const mesh::Vertex *source, int count,
                                             const pose::Matrix *camera, const pose::Plane *planes)
{
    auto &m = camera->m;
    for (int i = 0; i < count; ++i, out += 48) {
        double x = double(source[i].x) - m[3][0];
        double y = double(source[i].y) - m[3][1];
        double z = double(source[i].z) - m[3][2];
        auto axis = [&](int j) { return x*m[j][0] + y*m[j][1] + z*m[j][2]; };
        double u = axis(0), v = axis(1), depth = axis(2);
        unsigned mask = 0;
        for (int j = 0; j < 5; ++j) {
            auto &plane = planes[j];
            double distance = u*plane.x + v*plane.y + depth*plane.z;
            at<float>(out, 24 + 4*j) = float(distance);
            if (!(distance >= plane.distance)) mask |= 1u << j;
        }
        at<unsigned>(out, 44) = mask;
        at<mesh::Vertex>(out, 0) = {float(u), float(v), float(depth)};
    }
}
