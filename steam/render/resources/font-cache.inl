namespace fontCache {
using views::invoke;
struct Cache {
    HMODULE module;
    int borrowed, ready;
    P bitmap[8], smooth[8];
    int bitmapRefs[8], smoothRefs[8];
    P strings[16];
};
Cache &cache(P self) { return *reinterpret_cast<Cache *>(self); }

void destroy(P &font, bool smooth)
{
    if (!font) return;
    invoke(smooth ? 0x4b4089 : 0x4b6ed1, font);
    pictureFiles::release(font);
    font = nullptr;
}

// Prefer the first empty slot, then the last unreferenced entry.
int reserve(P *fonts, int *refs, bool smooth)
{
    int slot = -1;
    for (int i = 0; i < 8; ++i) {
        if (!refs[i]) slot = i;
        if (!fonts[i]) break;
    }
    if (slot >= 0) destroy(fonts[slot], smooth);
    return slot;
}

P resource(Cache &c, int id, const char *type, DWORD &size)
{
    HRSRC entry = FindResourceA(c.module, MAKEINTRESOURCEA(id), type);
    if (!entry) return nullptr;
    size = SizeofResource(c.module, entry);
    HGLOBAL handle = LoadResource(c.module, entry);
    return handle ? static_cast<P>(LockResource(handle)) : nullptr;
}

P attach(Cache &c, int slot, P data, int size, int id)
{
    if (!data) return nullptr;
    if (size < 8 + 256 * 8 || at<unsigned>(data, 0) != 0x0aaf0aaf) {
        pictureFiles::release(data);
        return nullptr;
    }
    P font = views::allocate(48);
    if (!font) {
        pictureFiles::release(data);
        return nullptr;
    }
    invoke(0x4b4058, font);
    invoke<int>(0x4b40e3, font, data, id);
    ++c.smoothRefs[slot];
    return c.smooth[slot] = font;
}
}

extern "C" void __fastcall CloseResourceCache(P self, void *)
{
    auto &c = fontCache::cache(self);
    if (c.ready) {
        for (int i = 0; i < 8; ++i) {
            fontCache::destroy(c.bitmap[i], false);
            fontCache::destroy(c.smooth[i], true);
        }
        if (!c.borrowed) FreeLibrary(c.module);
    }
    for (P &text : c.strings) {
        if (text) pictureFiles::release(text);
        text = nullptr;
    }
}

extern "C" P __fastcall FindSmoothFont(P self, void *, int id)
{
    using namespace fontCache;
    auto &c = cache(self);
    if (!c.ready) return nullptr;
    for (int i = 0; i < 8; ++i) {
        if (c.smooth[i] && invoke<int>(0x4b41e0, c.smooth[i]) == id) {
            ++c.smoothRefs[i];
            return c.smooth[i];
        }
    }
    int slot = reserve(c.smooth, c.smoothRefs, true);
    if (slot < 0) return nullptr;
    DWORD size{};
    P bytes = resource(c, id, "AAFONT", size);
    if (!bytes || !size || size > INT_MAX) return nullptr;
    P copy = views::allocate(size);
    if (copy) std::memcpy(copy, bytes, size);
    return attach(c, slot, copy, int(size), id);
}

extern "C" P __fastcall ReadSmoothFont(P self, void *, char *path, char *member)
{
    using namespace fontCache;
    auto &c = cache(self);
    int slot = reserve(c.smooth, c.smoothRefs, true);
    if (slot < 0) return nullptr;
    P manager = gameAbi::slot(gameSlot::packReader);
    P file = path ? invoke<P>(gameEntry::openGameArchive, manager, path, 0) : *game<P *>(0x564f18);
    if (!file || (!path && !member)) return nullptr;
    P data{};
    int size = 0;
    if (member) size = invoke<int>(gameEntry::readArchiveMember, manager, file, member, &data);
    else {
        size = at<int>(file, 0x15a);
        if (size > 0 && (data = views::allocate(size)))
            size = invoke<int>(gameEntry::readStream, manager, file, data, size);
    }
    if (path) invoke(gameEntry::closeStream, manager, file);
    return attach(c, slot, data, size, -1);
}

extern "C" P __fastcall FindBitmapFont(P self, void *, int id)
{
    using namespace fontCache;
    auto &c = cache(self);
    if (!c.ready) return nullptr;
    for (int i = 0; i < 8; ++i) {
        if (c.bitmap[i] && at<int>(c.bitmap[i], 13) == id) {
            ++c.bitmapRefs[i];
            return c.bitmap[i];
        }
    }
    int slot = reserve(c.bitmap, c.bitmapRefs, false);
    if (slot < 0) return nullptr;
    DWORD size{};
    P bytes = resource(c, id, "MOABFONT", size);
    constexpr unsigned header = 0x304;
    if (!bytes || size < header) return nullptr;
    int stride = at<unsigned short>(bytes, 0), height = bytes[2];
    unsigned length = stride * height;
    if (!length || length > size - header) return nullptr;
    P font = views::allocate(0x325);
    if (!font) return nullptr;
    invoke(0x4b6eab, font);
    std::memcpy(font + 0x15, bytes, header);
    P pixels = at<P>(font, 0x321) = views::allocate(length);
    P mono = views::allocate(0xfa), indexed = views::allocate(0xf8);
    if (!pixels || !mono || !indexed) {
        for (P block : {pixels, mono, indexed, font}) if (block) pictureFiles::release(block);
        return nullptr;
    }
    std::memcpy(pixels, bytes + header, length);
    c.bitmap[slot] = font;
    ++c.bitmapRefs[slot];
    std::snprintf(reinterpret_cast<char *>(font), 13, "%d", id);
    at<int>(font, 13) = id;
    at<short>(font, 19) = static_cast<short>(height);
    int width = stride * 8;
    at<P>(font, 0x31d) = invoke<P>(0x4be094, mono, width, height, pixels);
    at<P>(font, 0x319) = invoke<P>(0x4b7650, indexed, width, height);
    CopyCanvasRegion(indexed, nullptr, 0, 0, mono, {0, 0, width - 1, height - 1});
    at<short>(font, 17) = static_cast<short>(invoke<int>(gameEntry::bitmapTextWidth, font, game<P>(0x55eb00)) / 52);
    return font;
}
