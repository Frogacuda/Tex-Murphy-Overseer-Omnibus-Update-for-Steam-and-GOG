namespace raster
{
// Bitmap fonts use one coverage byte per glyph pixel. A nonzero byte
// writes the packed pen color, unlike the separate antialiased fonts.
template<unsigned Bytes>
static void label(P self, P text, int accelerators)
{
    P font = at<P>(self, 0x64);
    if (!font || !text || !*text) return;
    P atlas = at<P>(font, 0x319);
    if (!atlas) return;
    int x = at<int>(self, 0x4c), y = at<int>(self, 0x50);
    int height = at<short>(font, 0x13);
    unsigned color = at<unsigned>(self, 0x90);
    RECT clip = at<RECT>(self, 0x20);
    int width = views::invoke<int>(0x4b7024, font, text);
    int right = (std::min)(width, int(clip.right) - x + 1);
    int bottom = (std::min)(height, int(clip.bottom) - y + 1);
    int top = (std::max)(0, int(clip.top) - y);
    int left = (std::max)(0, int(clip.left) - x);
    if (right <= 0 || top >= bottom) return;

    int underline = -1, underlineWidth = 0;
    int column = 0;
    for (P p = text; *p && column < right; ++p) {
        bool marked = accelerators && *p == '&';
        if (marked && !*++p) break;
        int span = font[0x218 + *p];
        if (marked && underline < 0) {
            underline = x + column;
            underlineWidth = span;
        }
        int first = (std::max)(column, left);
        int end = (std::min)(column + span, right);
        if (first < end) {
            int start = at<unsigned short>(font, 0x18 + 2 * *p);
            for (int row = top; row < bottom; ++row) {
                P mask = reinterpret_cast<P>(point(atlas, start, row)) + (first - column);
                P dst = reinterpret_cast<P>(point(self, x + first, y + row));
                for (int i = first; i < end; ++i, dst += Bytes)
                    if (*mask++) memcpy(dst, &color, Bytes);
            }
        }
        column += span;
    }
    if (underline > 0) {
        at<int>(self, 0x4c) = underline;
        at<int>(self, 0x50) = y + height - 1;
        views::invoke(gameEntry::canvasLineTo, self, underline + underlineWidth - 1, y + height - 1);
        at<int>(self, 0x4c) = x + right;
        at<int>(self, 0x50) = y;
    }
}
}

extern "C" void __fastcall DrawGlyph32(P self, void *, P text, int accelerators)
{
    raster::label<4>(self, text, accelerators);
}

extern "C" void __fastcall DrawGlyph24(P self, void *, P text, int accelerators)
{
    raster::label<3>(self, text, accelerators);
}

extern "C" void __fastcall DrawGlyph16(P self, void *, P text, int accelerators)
{
    raster::label<2>(self, text, accelerators);
}

extern "C" void __fastcall DrawGlyph15(P self, void *, P text, int accelerators)
{
    raster::label<2>(self, text, accelerators);
}
