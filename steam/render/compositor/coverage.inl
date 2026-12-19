// RGB32 canvas pixels normally carry zero or FF in the unused byte. Preserve
// the destination contribution of translucent fills in that byte so even a
// game-side save-under / restore round trip retains coverage.
Pixel rgba(Pixel pixel, bool coverage)
{
    auto c = pixel & 0xffffffu;
    unsigned alpha = pixel >> 24;
    if (!coverage || !alpha)
        alpha = 255;
    return (alpha << 24) | (c & 0xff00) | (c >> 16) | ((c & 255) << 16);
}
Pixel covered(Pixel old, Pixel rgb, unsigned keep)
{
    if (keep == 255)
        return old;
    const unsigned prior = old == transparent ? 0 : ((old >> 24) ? old >> 24 : 255);
    unsigned alpha = 255 - ((255 - prior) * keep + 127) / 255;
    return (rgb & 0xffffff) | (alpha == 255 ? 0 : alpha << 24);
}
// Canvas spans select these operations from the drawing flags.
// Read the same fixed-point weights used for RGB. A tint parameter is
// a palette index, whereas both opacity modes supply a scalar.
struct CanvasBlend
{
    unsigned keep;
    bool inverse = false;

    static CanvasBlend raster(unsigned mode, unsigned parameter)
    {
        const unsigned complement = 255 - (parameter & 255);
        switch (mode)
        {
        case 5:
            return {game<P>(0x57d168)[(complement >> 1) * 256 + 255]};
        case 7:
            return {complement, true};
        case 10:
            return {game<P>(0x57d168)[game<unsigned *>(0x585188)[parameter] + 255]};
        case 13:
            return {game<P>(0x54bd0c)[complement * 256 + 255]};
        default: // 14 transforms source color only
            return {0};
        }
    }

    Pixel apply(Pixel old, Pixel rgb) const
    {
        if (!inverse)
            return covered(old, rgb, keep);
        // Undo a wash with the inverse of the source-over equation.
        if (!keep || old == transparent)
            return transparent;
        unsigned missing = ((255 - (old >> 24)) * 255 + keep / 2) / keep;
        if (missing >= 255)
            return transparent;
        return ((255 - missing) << 24) | (rgb & 0xffffff);
    }
};

// Native XRGB stores replace the spare byte. Mark only the pixels that
// need alpha so a keyed skip retains its exact value, even for black ink.
// The converter advances its scale and source cursors exactly once.
template <class Run> Pixel **blendSpan(CanvasBlend blend, Pixel *dst, unsigned count, Pixel *old, Run run)
{
    constexpr Pixel marker = 0xfe000000;
    bool partial = false;
    for (unsigned i = 0; i < count; ++i)
    {
        Pixel p = old[i] = dst[i];
        if (p == transparent || ((p >> 24) && (p >> 24) != 255))
        {
            dst[i] = marker | (p == transparent ? 0 : p & 0xffffff);
            partial = true;
        }
    }
    auto result = run();
    if (partial)
        for (unsigned i = 0; i < count; ++i)
        {
            Pixel p = old[i];
            if (p == transparent || ((p >> 24) && (p >> 24) != 255))
                dst[i] = (dst[i] >> 24) == 254 ? p : blend.apply(p, dst[i]);
        }
    return result;
}
