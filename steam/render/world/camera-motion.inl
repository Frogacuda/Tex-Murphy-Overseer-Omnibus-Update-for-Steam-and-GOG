namespace pose {
static void unitCross(float *out, const float *a, const float *b)
{
    float x = float(double(a[1])*b[2] - double(b[1])*a[2]);
    float y = float(double(a[2])*b[0] - double(b[2])*a[0]);
    float z = float(double(a[0])*b[1] - double(b[0])*a[1]);
    float length = float(std::sqrt(double(z)*z + double(y)*y + double(x)*x));
    out[0] = length > 0 ? x / length : x;
    out[1] = length > 0 ? y / length : y;
    out[2] = length > 0 ? z / length : z;
}
}

extern "C" void __cdecl NormalizeCameraBasis(pose::Matrix *matrix)
{
    auto &m = matrix->m;
    pose::unitCross(m[2], m[0], m[1]);
    pose::unitCross(m[0], m[1], m[2]);
}

extern "C" void __fastcall PitchCamera(P self, void *, float angle)
{
    if (!(std::abs(angle) >= 1.1920928955078125e-7f)) return;
    using pose::Matrix;
    auto &camera = at<Matrix>(self, 0x60);
    Matrix rotation{}, orientation = camera, result;
    for (int i = 0; i < 4; ++i) rotation.m[i][i] = 1;
    RotateCameraX(&rotation, nullptr, angle);
    for (int i = 0; i < 3; ++i) orientation.m[3][i] = 0;
    using Product = Matrix *(__cdecl *)(Matrix *, const Matrix *, const Matrix *);
    game<Product>(0x51200e)(&result, &rotation, &orientation);
    for (int i = 0; i < 3; ++i) result.m[3][i] = camera.m[3][i];
    camera = result;
    NormalizeCameraBasis(&camera);
    views::invoke(0x50dc11, self);
}

extern "C" void __fastcall PrepareProjection(P self, void *)
{
    for (int offset : {0x384, 0x388, 0x390, 0x3a0, 0x398, 0x39c, 0x3a4, 0x3c4})
        at<int>(self, offset) = 0;
    if (at<int>(self, 0x3d0)) {
        at<int>(self, 0x3d0) = 0;
        float w = at<float>(self, 0x3d8), h = at<float>(self, 0x3dc);
        at<float>(self, 12) = h / w;
        at<float>(self, 0) = at<float>(self, 0x3d4);
        at<float>(self, 0x10) = w;
        at<float>(self, 0x14) = -w;
        at<float>(self, 0x18) = w * 0.5f + at<float>(self, 0x3e0);
        at<float>(self, 0x1c) = h * 0.5f + at<float>(self, 0x3e4);
        views::invoke(0x50da37, self);
        views::invoke(0x50dc11, self);
    }
    float inverseNear = 1.0f / at<float>(self, 0x37c);
    at<float>(self, 0x3ac) = inverseNear;
    at<float>(self, 0x3a8) = float(1.0 / (inverseNear - 1.0 / at<float>(self, 0x3b0)));
}

extern "C" float __fastcall LimitCornerMotion(P self, void *, float distance, const float *point)
{
    constexpr float radius = 0.6f;
    double x = point[0], z = point[2];
    float twiceZ = float(z + z);
    float square = twiceZ * twiceZ;
    double c = (z*z + x*x - 0.36f) * 4;
    float hit = c > square ? twiceZ * 0.5f :
        float((twiceZ - std::sqrt(double(square) - float(c))) * 0.5);
    if (!(distance > hit)) return distance;
    float tangent = float(-(double(distance) - hit) * x / radius);
    at<float>(self, 0x10) = float((z - hit) * tangent / radius);
    at<float>(self, 0x18) = float(-x * tangent / radius);
    // Stay just short of contact, preserving the corrected collision margin.
    return hit - 0.00001f;
}
