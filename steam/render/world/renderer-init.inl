// Project a wider frustum before the game's BSP clip and projection passes.
METHOD Camera(P cam, void *, float w, float h, float x, float y, float fov)
try
{
    if (display && w > 0 && h > 0)
    {
        auto &d = *display;
        // The original picks a different horizontal FOV at aspect >1.4.
        // Preserve the full-height room's vertical angle continuously.
        fov = d.screen().horizontalFov(1.0471975512f);
        d.camera = {x, y, w, h};
        report("camera %.1f %.1f %.1f %.1f fov %.4f", x, y, w, h, fov);
    }
    at<int>(cam, 0x3d0) = 1;
    at<float>(cam, 0x3d4) = fov;
    at<float>(cam, 0x3d8) = w;
    at<float>(cam, 0x3dc) = h;
    at<float>(cam, 0x3e0) = x;
    at<float>(cam, 0x3e4) = y;
    return 0;
}
OV_FAILURE(E_FAIL)
METHOD Init(P r)
try
{
    if (!display)
        return E_FAIL;
    at<unsigned>(r, 4) = 0;
    at<unsigned>(r, 12) = 1;
    at<unsigned>(r, 0x1ac) = display->w;
    at<unsigned>(r, 0x1b0) = display->h;
    // D3D11 accepts rectangular textures with their original UV coordinates.
    at<unsigned>(r, 0x3078) = 0;
    report("D3D11 raster initialized");
    return 0;
}
OV_FAILURE(E_FAIL)
METHOD Noop(P)
try
{
    return 0;
}
OV_FAILURE(0)
METHOD Option(P, void *, int)
try
{
    return 0;
}
OV_FAILURE(0)
METHOD Filter(P, void *, int, int, int)
try
{
    return 0;
}
OV_FAILURE(0)
METHOD Bits(P)
try
{
    return 8;
}
OV_FAILURE(0)
METHOD Memory(P)
try
{
    return 96 * 1024 * 1024;
}
OV_FAILURE(0)
METHOD Budget(P, void *, int)
try
{
    return 96 * 1024 * 1024;
}
OV_FAILURE(0)
