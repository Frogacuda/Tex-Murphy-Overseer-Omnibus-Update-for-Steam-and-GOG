#include "canvas-span.inl"

// Apply alpha only to composited UI canvases. Raw save-under copies
// must retain their exact pixel values, including opaque black.
extern "C" Pixel **__fastcall Scan(P canvas, void *, Pixel **out, Pixel *src, Pixel *dst, unsigned count)
try
{
    if (display && canvas && dst && count && raster::state(canvas).bits==32) {
        auto &surface = raster::state(canvas);
        unsigned mode = (surface.flags >> 4) & 15;
        if ((mode==5 || mode==7 || mode==10 || mode==13 || mode==14) &&
            (display->inFrame || display->roomUI || display->movie.active || !display->held.empty())) {
            auto blend = CanvasBlend::raster(mode,surface.amount);
            return raster::run(canvas,out,src,dst,count,&blend);
        }
    }
    return raster::run(canvas,out,src,dst,count);
}
OV_FAILURE(out)

// FLC palette entries are XRGB. Only actual writes acquire opaque alpha.
extern "C" Pixel **__fastcall SpriteScan(P canvas, void *edx, Pixel **out, Pixel *src, Pixel *dst, unsigned count)
try
{
    if (display && canvas && dst && count && raster::state(canvas).bits==32) {
        auto flags = raster::state(canvas).flags;
        unsigned kind = flags & 7;
        if (!(flags&0xf0) && (kind==0 || kind==2))
            return raster::run(canvas,out,src,dst,count,nullptr,true);
    }
    return Scan(canvas,edx,out,src,dst,count);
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
