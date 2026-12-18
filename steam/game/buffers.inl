extern "C" void* reserveBuffer(unsigned size);

struct ScriptStorage {
    unsigned prefix[4];
    void* program;
    unsigned char state[0x992 - 0x14];
    ScriptStorage();
};

ScriptStorage::ScriptStorage()
{
    // Allocation can invoke the game's memory handler. Clear state first.
    auto* bytes = reinterpret_cast<volatile unsigned char*>(this);
    for (unsigned i = 0; i < 0x992; ++i) bytes[i] = 0;
    program = reserveBuffer(0x55f0);
}

MovieCaptionStorage::MovieCaptionStorage()
    : enabled(1), position(0), length(0), counters{}, bounds{}
{
    data = reserveBuffer(20000);
}

unsigned char ArchiveList::InsertAfter(void* value)
{
    auto* node = static_cast<Node*>(reserveBuffer(sizeof(Node)));
    if (!node) return 0;
    node->value = value;
    if (count) {
        node->previous = cursor;
        node->next = cursor->next;
        cursor->next->previous = node;
        cursor->next = node;
        ++index;
    } else {
        head = node;
        node->next = node->previous = node;
    }
    cursor = node;
    ++count;
    return 1;
}

void Resource32::Delete_Font(AAFont* font)
{
    for (int i = 0; i < 8; ++i) {
        if (aaFonts[i] != font || aaFontUsers[i]) continue;
        if (font) {
            font->releaseCachedFont();
            releaseStorage(font);
        }
        aaFonts[i] = nullptr;
    }
}

void ListBox::ResizeIndex()
{
    int oldSize = indexSize;
    indexSize += indexIncrement;
    auto* next = static_cast<int*>(reserveBuffer(indexSize * sizeof(int)));
    for (int i = 0; i < oldSize; ++i) next[i] = offsets[i];
    if (offsets) releaseStorage(offsets);
    offsets = next;
}

void ListBox::ResizeMem()
{
    int oldSize = memorySize;
    memorySize += memoryIncrement;
    auto* next = static_cast<char*>(reserveBuffer(memorySize));
    for (int i = 0; i < oldSize; ++i) next[i] = items[i];
    if (items) releaseStorage(items);
    items = next;
}

struct PaletteWriter {
    unsigned char reserved[0x94];
    unsigned* entries;

    __forceinline void ensurePalette()
    {
        if (!entries) entries = static_cast<unsigned*>(reserveBuffer(256 * sizeof(unsigned)));
    }

    void loadBgra(unsigned char*, int, int);
    void loadBgr(unsigned char*, int, int);
    void load555(unsigned char*, int, int);
};

// Source triples are six-bit VGA components. Only the BGRA variant
// clears the unused byte. The 555 writer also preserves the high bit.
void PaletteWriter::loadBgra(unsigned char* rgb, int first, int count)
{
    ensurePalette();
    for (int i = first; i < first + count; ++i) {
        auto* dest = reinterpret_cast<unsigned char*>(&entries[i]);
        dest[2] = rgb[3*i] << 2;
        dest[1] = rgb[3*i+1] << 2;
        dest[0] = rgb[3*i+2] << 2;
        dest[3] = 0;
    }
}

void PaletteWriter::loadBgr(unsigned char* rgb, int first, int count)
{
    ensurePalette();
    for (int i = first; i < first + count; ++i) {
        auto* dest = reinterpret_cast<unsigned char*>(&entries[i]);
        dest[2] = rgb[3*i] << 2;
        dest[1] = rgb[3*i+1] << 2;
        dest[0] = rgb[3*i+2] << 2;
    }
}

void PaletteWriter::load555(unsigned char* rgb, int first, int count)
{
    ensurePalette();
    for (int i = first; i < first + count; ++i) {
        unsigned red = (rgb[3*i] >> 1) & 31;
        unsigned green = (rgb[3*i+1] >> 1) & 31;
        unsigned blue = (rgb[3*i+2] >> 1) & 31;
        entries[i] = (entries[i] & ~0x7fffU) | (red << 10) | (green << 5) | blue;
    }
}

struct ImagePlanes {
    unsigned char reserved[0x3b4];
    void *first, *second, *third, *fourth, *reservedPlane, *sixth, *seventh;
    void release();
};

void ImagePlanes::release()
{
    if (first) releaseStorage(first);
    if (second) releaseStorage(second);
    if (seventh) releaseStorage(seventh);
    if (sixth) releaseStorage(sixth);
    if (third) releaseStorage(third);
    if (fourth) releaseStorage(fourth);
}

extern "C" Resource32* gameResources;
TGAImage::TGAImage(int id)
    : pixels(nullptr), image(nullptr), ownsPixels(0), ownsImage(0), flags(0)
{
    pixels = gameResources->readPixels(id, nullptr);
    ownsPixels = 1;
    format = 1;
}
