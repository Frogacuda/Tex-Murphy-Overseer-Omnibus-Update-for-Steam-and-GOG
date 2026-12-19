// Some game routines write through raw row pointers. Compare scanlines
// at presentation so those writes and save-under restores count as edits.
struct CanvasPlane
{
    struct Row
    {
        bool holes = false, changed = false;
        unsigned left = 0, right = 0, first = 0, end = 0;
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
                // Bound raw writes before replacing the comparison copy.
                unsigned first = 0, end = w;
                if (!resize) {
                    while (first < end && saved[first] == src[first]) ++first;
                    while (end > first && saved[end-1] == src[end-1]) --end;
                }
                row.first = first;
                row.end = end;
                memcpy(saved + first, src + first, (end-first) * sizeof(Pixel));
                row.holes = std::find(src, src + w, transparent) != src + w;
            }
            holes |= row.holes;
        }
        bool alpha = movie || (room && holes);
        bool all = resize || coverage != alpha;
        coverage = alpha;
        auto &dirty = damage.dirty;
        auto &visible = damage.visible;
        dirty = {w, h, 0, 0, 0, 1};
        visible = {w, h, 0, 0, 0, 1};
        for (unsigned y = 0; y < h; ++y)
        {
            auto &row = rows[y];
            if (all || row.changed)
            {
                dirty.top = std::min(dirty.top, y);
                dirty.bottom = y + 1;
                unsigned first = 0, end = w;
                if (!all) {
                    first = row.first;
                    end = row.end;
                }
                dirty.left = std::min(dirty.left, first);
                dirty.right = std::max(dirty.right, end);
                unsigned left = all ? first : std::min(row.left, first);
                unsigned right = all ? end : std::max(row.right, end);
                for (unsigned x = first; x < end; ++x)
                {
                    unsigned i = y * w + x;
                    Pixel p = source[i] == transparent ? 0 : rgba(source[i], coverage);
                    // Black is opaque panel ink. Only the text planes key out black.
                    pixels[i] = p;
                }
                auto line = pixels.data() + y * w;
                while (left < right && !line[left]) ++left;
                while (right > left && !line[right-1]) --right;
                row.left = left == right ? w : left;
                row.right = left == right ? 0 : right;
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
