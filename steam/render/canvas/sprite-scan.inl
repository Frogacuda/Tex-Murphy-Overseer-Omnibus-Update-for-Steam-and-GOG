// The shipped scan converter receives a hidden result pointer, two spans
// and ECX's pixel count on the stack. Preserve its original pointer result.
extern "C" Pixel **__fastcall Scan(P canvas, void *, Pixel **out, Pixel *src, Pixel *dst, unsigned count)
try
{
    auto nativeScan = game<Pixel **(__thiscall *)(P, Pixel **, Pixel *, Pixel *, unsigned)>(0x48d1d0);
    if (!display || !canvas || !dst || !count || count > 4096 || (unsigned(at<int>(canvas, 16)) + 1) / 8 != 4)
        return nativeScan(canvas, out, src, dst, count);
    auto &d = *display;

    auto mode = (at<unsigned short>(canvas, 0x5e) >> 4) & 15;
    // Parameterized canvas operations selected by 004A3D76.
    if ((mode != 5 && mode != 7 && mode != 10 && mode != 13 && mode != 14) ||
        !(d.inFrame || d.roomUI || d.movie.active || !d.held.empty()))
        return nativeScan(canvas, out, src, dst, count);
    return blendSpan(CanvasBlend::raster(mode, at<unsigned>(canvas, 0xe8)), dst, count, d.span.data(),
                     [&] { return nativeScan(canvas, out, src, dst, count); });
}
OV_FAILURE(out)
// FLC palette entries are XRGB. The spare byte is undefined even when
// the destination is a canvas that carries our premultiplied coverage.
// The native converter handles scaling and skips. Preserve skipped pixels
// and compare the color key using the six significant bits of each legacy palette channel.
Pixel spritePixel(Pixel before, Pixel after, bool keyed, Pixel key)
{
    if (before == after || (keyed && matchesPaletteKey(after, key)))
        return before;
    return after | 0xff000000u;
}
extern "C" Pixel **__fastcall SpriteScan(P canvas, void *edx, Pixel **out, Pixel *src, Pixel *dst, unsigned count)
try
{
    if (!display || !canvas || !dst || !count || count > display->span.size() || at<int>(canvas, 16) != 32 ||
        (at<unsigned short>(canvas, 0x5e) & 0xf0))
        return Scan(canvas, edx, out, src, dst, count);
    // 004A3FE0 selects 0 for a palette fill, 2 for indexed pixels
    // and 7 for a full RGB32 save-under restore. Leave restores intact.
    unsigned source = at<unsigned short>(canvas, 0x5e) & 7;
    if (source != 0 && source != 2)
        return Scan(canvas, edx, out, src, dst, count);
    auto old = display->span.data();
    std::copy_n(dst, count, old);
    auto ret =
        game<Pixel **(__thiscall *)(P, Pixel **, Pixel *, Pixel *, unsigned)>(0x48d1d0)(canvas, out, src, dst, count);
    bool keyed = (at<unsigned short>(canvas, 0x5e) & 8) != 0;
    Pixel key = at<Pixel>(canvas, 0xd4);
    for (unsigned i = 0; i < count; i++)
        dst[i] = spritePixel(old[i], dst[i], keyed, key);
    return ret;
}
OV_FAILURE(out)
// FLC shadow and antialias callbacks bypass Scan. Use the animation's
// saved background so repeated frames never accumulate opacity.
Pixel spriteOver(Pixel background, Pixel color, unsigned opacity)
{
    if (!opacity)
        return background;
    Pixel under = background == transparent ? 0 : background;
    Pixel rgb = 0;
    for (unsigned k = 0; k < 24; k += 8)
        rgb |= ((((color >> k) & 255) * opacity + ((under >> k) & 255) * (255 - opacity) + 127) / 255) << k;
    return covered(background, rgb, 255 - opacity);
}
extern "C" void __cdecl SpriteShadow(Pixel *dst, const Pixel *background)
try
{
    *dst = spriteOver(*background, 0, 128);
}
OV_FAILURE_VOID
extern "C" void __cdecl SpriteEdge(P anim, unsigned char weight, Pixel *dst, unsigned char index,
                                   const Pixel *background)
try
{
    auto palette = anim + 0xa8 + 3 * index;
    Pixel color = palette[0] | (palette[1] << 8) | (palette[2] << 16);
    unsigned scale = std::max(1u, at<unsigned>(anim, 0x3e0));
    *dst = spriteOver(*background, color, (std::min<unsigned>(weight, scale) * 255 + scale / 2) / scale);
}
OV_FAILURE_VOID
