namespace pose
{
struct Matrix { float m[4][4]; };
struct Key {
    unsigned time;
    float position[3], axis[3], angle;
};
static_assert(sizeof(Key) == 32 && sizeof(Matrix) == 64);

using Multiply = Matrix &(__thiscall *)(Matrix *, const Matrix &);
using Translate = Matrix &(__thiscall *)(Matrix *, const float *);
using Scale = Matrix &(__thiscall *)(Matrix *, float, float, float);

static Matrix *rotate(Matrix *matrix, float angle, int first, int second)
{
    Matrix rotation{};
    for (int i = 0; i < 4; ++i) rotation.m[i][i] = 1;
    float sine = float(std::sin(double(angle)));
    rotation.m[first][first] = rotation.m[second][second] = float(std::cos(double(angle)));
    rotation.m[first][second] = -sine;
    rotation.m[second][first] = sine;
    game<Multiply>(0x511c51)(matrix, rotation);
    return matrix;
}

static Matrix *evaluate(Matrix *out, const Matrix &base, const Key &key)
{
    // Axis-angle keyframes use the row-vector convention. Preserve the
    // order of the origin shift, half turn and handedness conversion.
    const double x = key.axis[0], y = key.axis[1], z = key.axis[2];
    const float s = float(std::sin(double(key.angle)));
    const float c = float(std::cos(double(key.angle)));
    const float t = 1 - c;
    Matrix rotation = {{
        {float(x*x*t+c),   float(y*x*t+z*s), float(z*x*t-y*s), 0},
        {float(y*x*t-z*s), float(y*y*t+c),   float(z*y*t+x*s), 0},
        {float(z*x*t+y*s), float(z*y*t-x*s), float(z*z*t+c),   0},
        {0, 0, 0, 1}
    }};
    *out = base;
    game<Multiply>(0x511c51)(out, rotation);
    game<Translate>(0x5123c6)(out, key.position);
    rotate(out, 3.141590118408203125f, 0, 2);
    game<Scale>(0x5126fa)(out, 1, 1, -1);
    return out;
}
}

extern "C" pose::Matrix *__fastcall RotateCameraX(pose::Matrix *matrix, void *, float angle)
{
    return pose::rotate(matrix, angle, 1, 2);
}

extern "C" pose::Matrix *__fastcall RotateCameraY(pose::Matrix *matrix, void *, float angle)
{
    return pose::rotate(matrix, angle, 0, 2);
}

extern "C" pose::Matrix *__fastcall ChannelTransform(P self, void *)
{
    auto keys = at<const pose::Key *>(self, 0x70);
    return pose::evaluate(&at<pose::Matrix>(self, 0x98), at<pose::Matrix>(self, 0x1c),
                          keys[at<unsigned>(self, 0x68)]);
}

extern "C" pose::Matrix *__fastcall SpatialTransform(P self, void *)
{
    auto keys = at<const pose::Key *>(self, 0xac);
    return pose::evaluate(&at<pose::Matrix>(self, 0xd4), at<pose::Matrix>(self, 0x44),
                          keys[at<unsigned>(self, 0x90)]);
}
