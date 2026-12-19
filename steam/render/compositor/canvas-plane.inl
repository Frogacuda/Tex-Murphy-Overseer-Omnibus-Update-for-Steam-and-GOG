using CanvasAddress = Pixel **(__thiscall *)(P, Pixel **, int, int);
Pixel *canvasRow(P canvas, int y)
{
    Pixel *row = nullptr;
    at<CanvasAddress>(at<P>(canvas, 0), 4)(canvas, &row, 0, y);
    return row;
}

// Some game routines write through raw row pointers. Compare scanlines
// at presentation so those writes and save-under restores count as edits.
struct CanvasPlane
{
    struct Row
    {
        bool holes = false, changed = false;
        unsigned left = 0, right = 0;
    };
    std::vector<Row> rows;
    std::vector<Pixel> previous, pixels;
    unsigned width = 0;
    bool coverage = false;
    CanvasDamage damage{};

    bool update(const Pixel *source, unsigned w, unsigned h, bool room, bool movie)
    {
        bool resize = width != w || rows.size() != h;
        previous.resize(w * h);
        pixels.resize(w * h);
        rows.resize(h);
        width = w;
        bool holes = false;
        for (unsigned y = 0; y < h; ++y)
        {
            auto &row = rows[y];
            auto src = source + y * w;
            auto saved = previous.data() + y * w;
            row.changed = resize || memcmp(saved, src, w * sizeof(Pixel)) != 0;
            if (row.changed)
            {
                memcpy(saved, src, w * sizeof(Pixel));
                row.holes = std::find(src, src + w, transparent) != src + w;
            }
            holes |= row.holes;
        }
        bool alpha = movie || (room && holes);
        bool all = resize || coverage != alpha;
        coverage = alpha;
        auto &dirty = damage.dirty;
        auto &visible = damage.visible;
        dirty = {0, h, 0, 0, 0, 1};
        visible = {w, h, 0, 0, 0, 1};
        for (unsigned y = 0; y < h; ++y)
        {
            auto &row = rows[y];
            if (all || row.changed)
            {
                dirty.top = std::min(dirty.top, y);
                dirty.bottom = y + 1;
                dirty.right = w;
                row.left = w;
                row.right = 0;
                for (unsigned x = 0; x < w; ++x)
                {
                    unsigned i = y * w + x;
                    Pixel p = source[i] == transparent ? 0 : rgba(source[i], coverage);
                    // Black is opaque panel ink. Only the text planes key out black.
                    pixels[i] = p;
                    if (p)
                    {
                        row.left = std::min(row.left, x);
                        row.right = x + 1;
                    }
                }
            }
            if (row.right)
            {
                visible.left = std::min(visible.left, row.left);
                visible.right = std::max(visible.right, row.right);
                visible.top = std::min(visible.top, y);
                visible.bottom = y + 1;
            }
        }
        if (dirty.right)
            ++damage.revision;
        return room && holes;
    }
};
