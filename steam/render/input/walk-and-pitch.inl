namespace walking
{
struct Vec
{
    float x, y, z;
};
static_assert(sizeof(Vec) == 12);

// A single long tangent can carry the player away from a rounded corner.
// Resample the requested direction as contact changes. Keep ordinary free
// movement on one sweep and leave floor, camera and input updates alone.
template<class Sweep>
Vec advance(Vec start, Vec delta, Vec &slide, Sweep sweep)
{
    Vec first = sweep(start, delta, slide);
    if (!slide.x && !slide.z)
        return first;

    // Limit each contact step to 1/25 of the 0.6-unit collision radius.
    // Cap work during stalls. Short moves use the caller's normal slide.
    const float steps = std::hypot(delta.x, delta.z) * 1000.f / 24.f;
    if (!(steps > 1))
        return first;
    const unsigned count = unsigned(std::min(64.f, std::ceil(steps)));
    const Vec step{delta.x / count, delta.y / count, delta.z / count};
    double x = 0, y = 0, z = 0;
    auto position = [&]() { return Vec{float(start.x + x), float(start.y + y), float(start.z + z)}; };
    for (unsigned i = 0; i < count; ++i)
    {
        Vec tangent{};
        Vec part = sweep(position(), step, tangent);
        x += part.x;
        y += part.y;
        z += part.z;
        if (tangent.x || tangent.z)
        {
            Vec unused{};
            part = sweep(position(), tangent, unused);
            x += part.x;
            y += part.y;
            z += part.z;
        }
    }
    slide = {}; // Both passes have already been applied for every substep.
    return {float(x), float(y), float(z)};
}
}
extern "C" walking::Vec *__fastcall WalkSweep(P plane, void *, walking::Vec *result, walking::Vec start,
                                             walking::Vec delta, walking::Vec *slide)
try
{
    using walking::Vec;
    auto move = game<Vec *(__thiscall *)(P, Vec *, Vec, Vec, Vec *)>(0x51086f);
    *result = walking::advance(start, delta, *slide, [&](Vec origin, Vec motion, Vec &tangent) {
        Vec out{};
        move(plane, &out, origin, motion, &tangent);
        return out;
    });
    return result;
}
OV_FAILURE(result)
template<class Tick>
void pitchStep(P scene, unsigned ms, float &remaining, Tick tick)
{
    if (!ms || !remaining)
    {
        tick(scene, ms);
        return;
    }
    auto &rate = at<float>(scene, 0x95c);
    auto &centering = at<int>(scene, 0x948);
    // Direct pitch input takes over without stacking velocities or
    // leaving a delayed wheel movement when the key is released.
    if (rate && !centering)
    {
        remaining = 0;
        tick(scene, ms);
        return;
    }
    // Use the same degrees per second as unmodified keyboard pitch.
    // Discard excess travel at either stop so reversal responds at once.
    const float speed = std::abs(at<float>(scene, 0x970));
    const float pitch = at<float>(scene, 0x938);
    remaining = std::clamp(remaining, -90.f - pitch, 90.f - pitch);
    const float seconds = ms / 1000.f;
    const float step = std::clamp(remaining, -speed * seconds, speed * seconds);
    remaining -= step;
    centering = 0;
    rate = step / seconds;
    tick(scene, ms);
    rate = 0;
}
extern "C" void __fastcall WheelTick(P scene, void *, unsigned ms)
try
{
    auto tick = game<gameAbi::Method<void, unsigned>>(0x4f8614);
    auto d = display.get();
    if (d && controls::current().modern) controls::tick(scene,ms,*d);
    if (!d || !d->wheelDegrees)
        return tick(scene, ms);
    if (!d->roomInput() || !motionEnabled())
        d->wheelDegrees = 0;
    pitchStep(scene, ms, d->wheelDegrees, tick);
}
OV_FAILURE_VOID
extern "C" void __fastcall LookCenter(P cursor, void *, int x, int y)
try
{
    if (display)
    {
        x = display->w / 2;
        y = display->h / 2;
        P root = gameAbi::slot(gameSlot::rootView);
        if (root)
        {
            at<int>(root, 0x90) = x;
            at<int>(root, 0x94) = y;
        }
    }
    if (!controls::current().modern) game<gameAbi::Method<void, int, int>>(gameEntry::positionGamePointer)(cursor, x, y);
}
OV_FAILURE_VOID
