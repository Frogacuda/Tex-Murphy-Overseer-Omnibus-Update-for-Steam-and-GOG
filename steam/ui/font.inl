// Original anti-aliased font data. Advances are unsigned, but side bearings
// can be negative. An ampersand marks a keyboard shortcut in a control label.
struct MovieFontData {
    struct Glyph {
        unsigned char width, height;
        signed char leftSpacing, rightSpacing;
        unsigned offset;
    };
    unsigned signature, reserved;
    Glyph glyphs[256];
};
static_assert(sizeof(MovieFontData::Glyph) == 8);

class AAFont {
    MovieFontData* data;
    int loaded, resourceId;
public:
    void release();
    void releaseCachedFont();
    int measure(char*);
    AAFont* initialize();
    int TextWidth(char*);
    __forceinline int PairWidth(unsigned char, unsigned char);
    int Attach(MovieFontData*, int);
    __forceinline unsigned firstGlyphHeight() const { return data->glyphs[0].height; }
    int DialogWidth();
    int DialogHeight();
    int ResourceId();
    int LabelWidth(char*);
};

int AAFont::Attach(MovieFontData* packed, int id)
{
    data = packed;
    if (data->signature != 0x0aaf0aaf) return loaded = 0;
    resourceId = id;
    auto& space = data->glyphs[' '];
    space.width = static_cast<unsigned char>(space.width + space.leftSpacing + space.rightSpacing);
    space.leftSpacing = space.rightSpacing = 0;
    return loaded = 1;
}

int AAFont::DialogWidth() { return data->glyphs['0'].width - 1; }
int AAFont::DialogHeight() { return data->glyphs['0'].height; }
int AAFont::ResourceId() { return resourceId; }

int AAFont::PairWidth(unsigned char current, unsigned char following)
{
    if (!current) return 0;
    const auto& glyph = data->glyphs[current];
    int width = glyph.width;
    if (following) width += glyph.rightSpacing + data->glyphs[following].leftSpacing;
    return width;
}

int AAFont::TextWidth(char* text)
{
    int width = 0;
    const auto* p = reinterpret_cast<const unsigned char*>(text);
    for (; p && *p; ++p) width += PairWidth(*p, p[1]);
    return width;
}

int AAFont::LabelWidth(char* text)
{
    int width = 0;
    const auto* p = reinterpret_cast<const unsigned char*>(text);
    for (; p && *p; ++p) {
        if (*p == '&') continue;
        const unsigned char next = p[1] == '&' ? p[2] : p[1];
        const auto& glyph = data->glyphs[*p];
        width += glyph.width;
        if (next) width += glyph.rightSpacing + data->glyphs[next].leftSpacing;
    }
    return width;
}

#pragma pack(push, 1)
class Font {
    char reserved[0x218];
    unsigned char widths[256];
    char reserved318;
    CursorImage *primary, *secondary;
    void* reserved321;
public:
    Font();
    ~Font();
    void releaseBitmapFont();
    int GlyphWidth(unsigned char code);
    int TextWidth(char*);
    int LabelWidth(char*);
};
#pragma pack(pop)

Font::Font() : reserved321(0) {}

int Font::TextWidth(char* text)
{
    int width = 0;
    for (auto* p = reinterpret_cast<unsigned char*>(text); *p; ++p)
        width += widths[*p];
    return width;
}

int Font::LabelWidth(char* text)
{
    int width = 0;
    for (auto* p = reinterpret_cast<unsigned char*>(text); *p; ++p)
        if (*p != '&') width += widths[*p];
    return width;
}

int Font::GlyphWidth(unsigned char code) { return code ? widths[code] : 0; }

struct SpacedLabel {
    char reserved[0xec];
    AAFont* font;
    int width(char* text);
    char gap[0x130-0xf0];
    int tracking;
    void draw(Canvas*,int,int,char*);
};

int SpacedLabel::width(char* text)
{
    int spacing = font->firstGlyphHeight() / 3;
    int width = font->TextWidth(text);
    for (; *text; ++text) width -= spacing;
    return width;
}

// Return the first byte for the next line. The display width excludes the
// separator at the last word break. Mode 1 discards overflow up to a hard
// line break, and mode 2 joins input lines with a space.
extern "C" char* WrapMovieCaption(char* text, int limit, unsigned char mode,
                                   char* line, int* width, void* font, unsigned char antialias)
{
    if (!text) {
        if (line) *line = 0;
        return nullptr;
    }
    if (!line) {
        while (*text) ++text;
        return text;
    }

    auto bitmap = static_cast<Font*>(font);
    auto smooth = static_cast<AAFont*>(font);
    char* nextWord = nullptr;
    char* separator = nullptr;
    short breakWidth = 0;
    *width = 0;
    char* begin = line;
    if (limit < 0) limit = 0;
    while (*width <= limit) {
        unsigned char ch = *text++;
        if (!ch) {
            --text;
            break;
        }
        if (ch == '\r' || ch == '\n') {
            if (!(mode & 2)) break;
            if (ch == '\r') continue;
            ch = ' ';
        }
        if (ch == ' ') {
            nextWord = text;
            separator = line;
            breakWidth = short(*width);
        }
        int advance = antialias ? smooth->PairWidth(ch, *text) : bitmap->GlyphWidth(ch);
        *line++ = char(ch);
        *width += advance;
        if (*width <= limit) continue;
        if (breakWidth) {
            text = nextWord;
            line = separator;
            *width = breakWidth;
        } else {
            // A retained line must consume at least one glyph, even when
            // the available width is narrower than that glyph.
            if (!(mode & 1) && line == begin + 1) break;
            *width -= advance;
            --text;
            --line;
            if (mode & 1) {
                while (*text && *text != '\r' && *text != '\n') ++text;
                if (*text) ++text;
            }
        }
        break;
    }
    *line = 0;
    return text;
}

extern "C" void AcquireFontIntensityTables();
AAFont* AAFont::initialize()
{
    loaded = 0;
    data = nullptr;
    AcquireFontIntensityTables();
    return this;
}
