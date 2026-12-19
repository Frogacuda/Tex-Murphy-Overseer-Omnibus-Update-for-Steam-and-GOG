namespace controlPaint {
// Owner-drawn rows share the list's scrollable surface. Keep the font and
// clip local to each callback so later rows use the list's own defaults.
struct TextScope {
    P canvas;
    P &font;
    P previous;
    explicit TextScope(P c) : canvas(c), font(at<P>(c, 0x68)), previous(font) {}
    ~TextScope() { font = previous; }
    int height() const { return at<P>(font, 0)[9]; }
    int width(char *s) const { return invoke<int>(gameEntry::smoothTextWidth, font, s); }
    void draw(int x, int y, char *s) const
    {
        position(canvas, x, y);
        invoke(gameEntry::drawText, canvas, s, 0);
    }
};

void fillRow(const DrawItem &row, bool selected)
{
    SelectCanvasRaster(row.canvas, nullptr, 0, -1);
    at<int>(row.canvas, 0x58) = 1;
    pen(row.control, row.canvas, selected ? 0x71 : 0x50);
    const auto &b = row.bounds;
    DrawCanvasRectangle(row.canvas, nullptr, b.left, b.top, b.right, b.bottom);
    enableTransparency(row.canvas);
}
}

extern "C" void __fastcall PaintSaveColumns(P self, void *, controlPaint::DrawItem *item)
{
    using namespace controlPaint;
    unsigned char row[288]{};
    invoke<int>(0x4e53ad, item->control, item->index, row);
    invoke(0x46d15c, self, row);
    for (int i = 0; i < 6; ++i) {
        auto &box = at<Region>(self, 8 + 44*i);
        box.top = item->bounds.top;
        box.bottom = item->bounds.bottom;
    }
    P canvas = item->canvas;
    auto &clip = at<Region>(canvas, 0x20);
    const Region limits = at<Region>(canvas, 0x30), saved = clip;
    const bool selected = item->flags & 1, focused = item->flags & 16;
    fillRow(*item, selected);
    pen(item->control, canvas, selected ? (focused ? 0x65 : 0x74) : 0x5c);
    TextScope text(canvas);
    for (int i = 0; i < 6; ++i) {
        P column = self + 4 + 44*i;
        const auto &box = at<Region>(column, 4);
        unsigned offset = at<unsigned>(column, 36);
        if (offset >= sizeof(row)) continue;
        char *field = reinterpret_cast<char *>(row + offset);
        clip = intersectInclusive(box, limits);
        if (clip.right < 0) continue;
        int x = (column[41] & 64) ? box.right - text.width(field) : box.left;
        text.draw(x, box.top + 1, field);
    }
    if (selected) ShowSavedDetails(self, nullptr, row);
    clip = intersectInclusive(saved, limits);
}

extern "C" void __fastcall PaintHelpRow(P self, void *, controlPaint::DrawItem *item)
{
    using namespace controlPaint;
    if (at<int>(item->control, 0x24) != 0x802) return;
    char line[512]{};
    invoke<int>(0x44d5f1, at<P>(self, 0x105), item->index, line);
    if (line[0] == '\\' && line[1] == '-') return;
    const bool heading = line[0] == '\\' && line[1] == '*';
    TextScope text(item->canvas);
    Region &box = item->bounds;
    if (heading) {
        text.font = at<P>(self, 0x11a);
        box.top -= box.height();
    } else {
        fillRow(*item, false);
    }
    pen(self, item->canvas, int(item->data) >= 0 ? 0x7d : 0x5c);
    // Preserve empty cells, including the middle cell of "label||shortcut".
    char *field = line + (heading ? 2 : 0);
    for (int i = 0; i < 3; ++i) {
        char *separator = std::strchr(field, '|');
        if (separator) *separator = 0;
        int x = box.left + 2, y = box.top + 1;
        if (!i) y = heading ? box.bottom - text.height() - 1 : box.top;
        else if (i == 1) x = box.left + box.width()/2 - text.width(field)/2;
        else x = box.right - 2 - text.width(field);
        text.draw(x, y, field);
        if (!separator) break;
        field = separator + 1;
    }
}

extern "C" void __fastcall PaintDocumentPreview(P self, void *) try
{
    using namespace controlPaint;
    Paint paint(nullptr);
    P canvas = paint.canvas;
    const int left = at<int>(self, 0x272), top = at<int>(self, 0x276);
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    at<int>(canvas, 0x58) = 1;
    auto &ink = at<Pixel>(canvas, 0x90);
    ink = *game<Pixel *>(0x594058);
    DrawCanvasRectangle(canvas, nullptr, left, top, left + 640, top + 480);
    ink = *game<Pixel *>(0x594008);
    DrawCanvasRectangle(canvas, nullptr, left + 150, top, left + 490, top + 480);
    ink = *game<Pixel *>(0x594058);

    char *source = at<char *>(self, 0x191);
    if (!source) return;
    TextScope text(canvas);
    P body = *game<P *>(0x53e860);
    int x = left + 165, y = top + 30;
    auto paragraph = [&](char *cursor, bool skipBlank) {
        using Wrap = char *(__cdecl *)(char *, int, int, char *, int *, P, int);
        auto wrap = game<Wrap>(gameEntry::wrapMovieCaption);
        std::vector<char> line(std::strlen(cursor) + 2);
        while (*cursor) {
            int pixels = 0;
            char *next = wrap(cursor, 280, 1, line.data(), &pixels, body, 1);
            if (!skipBlank || line[0]) {
                text.draw(x + 25, y, line.data());
                y += text.height();
            }
            if (!next || next <= cursor) break;
            cursor = next;
        }
    };
    if (at<int>(self, 0x25a) == 32) {
        text.font = body;
        if (char *start = std::strchr(source, '\n')) paragraph(start, true);
        return;
    }
    text.font = *game<P *>(0x53e864);
    text.draw(x, y, invoke<char *>(gameEntry::lookupGameString, gameAbi::slot(gameSlot::resources), 0x238c));
    y += text.height();
    position(canvas, x, y);
    CanvasLineTo(canvas, nullptr, left + 475, y);
    y += 20;
    text.font = body;

    // Only the label before the tilde and the Info section are printed.
    char *label = std::strchr(source, ':');
    if (!label) return;
    while (label > source && label[-1] != ' ') --label;
    char *end = std::strchr(label, '~');
    if (!end) return;
    std::string title(label, end);
    text.draw(x, y, title.data());
    y += 2 * text.height();
    char *info = std::strstr(end, game<char *>(0x53d4e4));
    if (!info || std::strlen(info) < 7) return;
    text.draw(x, y, game<char *>(0x53d4ec));
    y += 2 * text.height();
    paragraph(info + 7, false);
}
OV_FAILURE_VOID
