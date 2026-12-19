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
