struct DragOverlay
{
    P item = nullptr;
    int x = 0, y = 0;

    struct SpriteRow
    {
        Pixel *pixels;
        Pixel *palette;
        int offset;
        Pixel operator[](int x) const
        {
            return palette ? palette[reinterpret_cast<P>(pixels)[offset + x]] : pixels[offset + x];
        }
    };
    // Resolve indexed artwork before filtering. Transparent texels have
    // zero RGB as well as zero alpha, so their key never bleeds into edges.
    static UiSprite sprite(std::vector<Pixel> &pixels, int x, int y, P source, int offset, int w, int h, Pixel key, bool keyed = true)
    {
        int depth = at<int>(source, 16);
        Pixel *palette = depth == 8 ? at<Pixel *>(source, 0x94) : nullptr;
        if ((depth != 32 && !palette) || w <= 0 || h <= 0 || w > 8192 || h > 8192)
            return {};
        pixels.resize(size_t(w) * h);
        for (int j = 0; j < h; ++j) {
            SpriteRow row{canvasRow(source, j), palette, offset};
            for (int i = 0; i < w; ++i) {
                Pixel c = row[i];
                pixels[j * w + i] = keyed && matchesPaletteKey(c, key) ? 0 : rgba(c, false);
            }
        }
        return {pixels.data(), unsigned(w), unsigned(h), {0, 0, float(w), float(h)}, float(x), float(y)};
    }
    void prepare(UiOverlays &out, std::vector<Pixel> &icon, std::vector<Pixel> &pointer) const
    {
        const Pixel key = *game<Pixel *>(0x56721c);
        out.item = sprite(icon, x, y, item, 0, at<int>(item, 8), at<int>(item, 12), key);

        // Redraw only the active pointer frame over the item, including its hotspot.
        P manager = gameAbi::slot(gameSlot::windows);
        P cursor = manager ? gameView::windows(manager).cursor : nullptr;
        if (!cursor || at<int>(cursor, 0x38) != 0x82 || at<int>(cursor, 0x34) <= 0 || !at<int>(cursor, 0x5c) ||
            !at<int>(cursor, 0x180))
            return;
        P sheet = at<P>(cursor, 0x44);
        if (!sheet)
            return;
        int w = at<int>(cursor, 0x50), h = at<int>(cursor, 0x54);
        int frame = std::abs(at<int>(cursor, 0x170));
        if (w <= 0 || h <= 0 || frame >= at<int>(sheet, 8) / w || h > at<int>(sheet, 12))
            return;
        int cx = at<int>(cursor, 0x184) - at<int>(cursor, 0x48);
        int cy = at<int>(cursor, 0x188) - at<int>(cursor, 0x4c);
        out.cursor = sprite(pointer, cx, cy, sheet, frame * w, w, h, key);
    }
};
