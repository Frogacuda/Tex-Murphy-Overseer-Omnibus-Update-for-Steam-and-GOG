namespace pose {
struct Plane { float x, y, z, distance; };
static_assert(sizeof(Plane) == 16);
}

extern "C" void __fastcall SetProjectionPlanes(P self, void *)
{
    // The authored field of view is horizontal. Derive the vertical angle
    // from the viewport so wide modes do not stretch the projection.
    constexpr double pi = 3.141592654;
    float half = at<float>(self, 0) * 0.5f;
    float width = at<float>(self, 4);
    float focal = float(width / (2 * std::tan(double(half))));
    at<float>(self, 0x380) = focal;
    float height = width * at<float>(self, 12);
    at<float>(self, 8) = height;
    float vertical = float(std::atan(0.5 * height / focal));
    float x = float(std::cos(pi - half)), zx = float(std::sin(pi - half));
    float y = float(std::cos(pi - vertical)), zy = float(std::sin(pi - vertical));
    auto planes = reinterpret_cast<pose::Plane *>(self + 0x330);
    planes[0] = {0, y, zy, 0.0001f};
    planes[1] = {0, -y, zy, 0.0001f};
    planes[2] = {x, 0, zx, 0.0001f};
    planes[3] = {-x, 0, zx, 0.0001f};
    planes[4] = {0, 0, 1, 0.5f};
}

extern "C" void __fastcall UpdateFrustum(P self, void *)
{
    using namespace pose;
    auto &camera = at<Matrix>(self, 0x60);
    auto &view = at<Matrix>(self, 0x20);
    view = camera;
    float offset = -at<float>(self, 0x380) / 3;
    float shift[3];
    for (int i = 0; i < 3; ++i) shift[i] = offset * camera.m[2][i];
    game<Translate>(0x5123c6)(&view, shift);
    auto origin = view.m[3];
    using Transform = void (__cdecl *)(Plane *, const Plane *, const Matrix *);
    for (int i = 0; i < 5; ++i) {
        Plane &p = at<Plane>(self, 0x2e0 + i * 16);
        game<Transform>(0x516887)(&p, &at<Plane>(self, 0x330 + i * 16), &camera);
        p.distance = float(double(p.y)*origin[1] + double(p.z)*origin[2] + double(p.x)*origin[0]);
    }
}

extern "C" void __fastcall YawCamera(P self, void *, float angle)
{
    using pose::Matrix;
    if (!(std::abs(angle) >= 1.1920928955078125e-7f)) return;
    auto &camera = at<Matrix>(self, 0x60);
    auto &inverse = at<Matrix>(self, 0xa0);
    Matrix rotation{}, orientation = camera, result;
    for (int i = 0; i < 4; ++i) rotation.m[i][i] = 1;
    RotateCameraY(&rotation, nullptr, -angle);
    for (int i = 0; i < 3; ++i) orientation.m[3][i] = 0;
    using Product = Matrix *(__cdecl *)(Matrix *, const Matrix *, const Matrix *);
    auto multiply = game<Product>(0x51200e);
    multiply(&result, &orientation, &rotation);
    for (int i = 0; i < 3; ++i) result.m[3][i] = camera.m[3][i];
    camera = result;
    NormalizeCameraBasis(&camera);
    multiply(&result, &rotation, &inverse);
    inverse = result;
    NormalizeCameraBasis(&inverse);
    UpdateFrustum(self, nullptr);
}
