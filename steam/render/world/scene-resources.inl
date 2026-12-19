namespace sceneFiles {
// Scene records retain pointers into their backing files. Allocate with the
// same allocator used by the game when the room is unloaded.
struct File {
    P bytes = nullptr;
    DWORD size = 0;
    explicit File(const char *path, const char *fallback = nullptr)
    {
        load(path);
        if (!bytes && fallback) load(fallback);
    }
    void load(const char *path)
    {
        HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                                  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) return;
        LARGE_INTEGER length{};
        if (GetFileSizeEx(file, &length) && length.QuadPart > 0 && length.QuadPart <= INT_MAX) {
            bytes = views::allocate(length.LowPart);
            DWORD read = 0;
            if (bytes && ReadFile(file, bytes, length.LowPart, &read, nullptr) && read == length.LowPart)
                size = read;
        }
        CloseHandle(file);
    }
    ~File() { if (bytes) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(bytes); }
    bool contains(unsigned start, unsigned count, unsigned stride) const
    {
        return start <= size && count <= (size-start)/stride;
    }
    P take() { P data = bytes; bytes = nullptr; return data; }
};

extern "C" void __fastcall LoadSceneImages(P scene, void *, const char *path)
{
    File file(path);
    if (file.size < 20) return;
    unsigned count = at<unsigned>(file.bytes, 4);
    unsigned start = at<unsigned>(file.bytes, 8), palette = at<unsigned>(file.bytes, 16);
    if (!file.contains(start, count, 0x1d0) || palette > file.size || count > INT_MAX/1024) return;
    P entries = file.bytes + start;
    for (unsigned i = 0; i < count; ++i)
        if (at<unsigned>(entries + i*0x1d0, 0x38) > file.size) return;
    P tables = views::allocate(count*1024);
    if (!tables && count) return;
    for (unsigned i = 0; i < count; ++i) {
        P entry = entries + i*0x1d0;
        if (at<int>(scene, 0x28)) at<unsigned>(entry, 0x14) |= 8;
        at<int>(entry, 0x28) = 0;
        P pixels = file.bytes + at<unsigned>(entry, 0x38);
        at<P>(entry, 0x38) = at<P>(entry, 0x40) = pixels;
        at<P>(entry, 0x3c) = file.bytes + palette;
        at<P>(entry, 0x1c) = tables + i*1024;
    }
    at<P>(scene, 0xa0) = entries;
    at<P>(scene, 0xa8) = file.bytes + palette;
    at<unsigned>(scene, 0x68) = count;
    at<P>(scene, 0x18) = tables;
    at<P>(scene, 0x10) = file.take();
}

extern "C" void __fastcall LoadSceneDirectory(P scene, void *, const char *path)
{
    File file(path);
    if (file.size < 64) return;
    unsigned count = at<unsigned>(file.bytes, 8), start = at<unsigned>(file.bytes, 32);
    if (!file.contains(start, count, 4)) return;
    P index = file.bytes + start;
    for (unsigned i = 0; i < count; ++i) {
        unsigned offset = at<unsigned>(index, i*4);
        if (!file.contains(offset, 1, 8)) return;
        P entry = file.bytes + offset;
        unsigned data = at<unsigned>(entry, 4);
        if (data > file.size) return;
        at<P>(entry, 4) = file.bytes + data;
        at<P>(index, i*4) = entry;
    }
    at<unsigned>(scene, 0x6c) = count;
    at<P>(scene, 0xac) = index;
    at<P>(scene, 0x14) = file.take();
}

extern "C" void __fastcall LoadSceneMotion(P scene, void *, const char *path)
{
    File file(path);
    if (file.size < 4) return;
    P motion = views::allocate(0x30);
    if (!motion) return;
    memset(motion, 0, 0x30);
    at<unsigned>(motion, 4) = at<unsigned>(file.bytes, 0);
    at<P>(motion, 0x10) = file.bytes + 4;
    at<P>(scene, 0xc0) = motion;
    at<P>(scene, 0xc4) = file.take();
}

extern "C" void __fastcall CombineSceneMasks(P scene, void *)
{
    if (!at<int>(scene, 0x38)) return;
    P masks = at<P>(scene, 0x74);
    bool additive = at<int>(masks, 8) == 1;
    for (int word = 0; word < at<int>(masks, 0x2c); ++word) {
        unsigned result = additive ? 0 : ~0u;
        for (int i = 0; i < at<int>(masks, 0); ++i) {
            bool enabled = at<int *>(masks, 4)[i] != 0;
            if (enabled != additive) continue;
            P record = at<P>(masks, 0x34) + i*12;
            unsigned bits = at<unsigned *>(record, 8)[word];
            if (additive) result |= bits;
            else result &= ~bits;
        }
        at<unsigned *>(masks, 0x30)[word] = result | at<unsigned *>(masks, 0x18)[word];
    }
}

extern "C" int __fastcall CollectSceneRegions(P scene, void *, unsigned x, unsigned y, unsigned z, unsigned flags)
{
    CombineSceneMasks(scene, nullptr);
    P visible = at<P>(scene, 0x128);
    unsigned *hidden = at<unsigned *>(at<P>(scene, 0x12c), 8);
    unsigned *allowed = at<int>(scene, 0x38) ? at<unsigned *>(at<P>(scene, 0x74), 0x30) : nullptr;
    for (int i = 0; i < at<int>(visible, 4); ++i)
        at<unsigned *>(visible, 8)[i] = (allowed ? allowed[i] : ~0u) & ~hidden[i];
    return at<int>(scene, 0xe0) = views::invoke<int>(0x514e71, at<P>(scene, 0xcc),
                                                     x, y, z, flags, at<P>(scene, 0x114));
}
}

namespace sceneFiles {
extern "C" void __fastcall ReleaseSceneResources(P scene, void *)
{
    auto release = game<void(__cdecl *)(P)>(gameEntry::freeGameObject);
    auto drop = [release](P owner, int offset) {
        if (P data = at<P>(owner, offset)) release(data);
    };
    drop(scene, 4);
    drop(scene, 8);
    drop(scene, 0xa4);
    // Both arrays have a four-byte allocation count and trivial destructors.
    if (P variants = at<P>(scene, 0x94)) release(variants-4);
    drop(scene, 0x10);
    drop(scene, 0x18);
    drop(scene, 0x8c);
    if (P tree = at<P>(scene, 0xcc)) {
        views::invoke(0x514618, tree);
        release(tree);
    }
    drop(scene, 0x114);
    drop(scene, 0xc);
    drop(scene, 0x14);
    if (at<P>(scene, 0xb0)) {
        if (P data = at<P>(scene, 0xb4)) {
            drop(data, 0x10);
            drop(data, 0x14);
            drop(data, 0x20);
            release(data);
        }
        drop(scene, 0xb0);
    }
    if (at<P>(scene, 0xc4)) {
        drop(scene, 0xc0);
        drop(scene, 0xc4);
    }
    if (HFILE handle = at<HFILE>(scene, 0)) _lclose(handle);
    // Both track orderings share one allocation.
    drop(scene, 0x120);
    if (P tracks = at<P>(scene, 0x90)) release(tracks-4);
    if (P masks = at<P>(scene, 0x74)) {
        drop(masks,4); // Enabled flags and combined mask share one allocation.
        release(masks);
    }
    for (int offset : {0x12c, 0x128}) {
        if (P bits = at<P>(scene, offset)) {
            drop(bits, 8);
            release(bits);
        }
    }
}

extern "C" void __fastcall RefreshSceneRegions(P scene, void *, P context)
{
    P tree = at<P>(scene, 0xcc);
    int count = at<int>(scene, 0x4c);
    int &current = at<int>(scene, 0x118);
    P *previous = at<P *>(scene, 0x120 + 4*current);
    current = 1 - current;
    P *next = at<P *>(scene, 0x120 + 4*current);
    int &fixed = at<int>(scene, 0x11c);
    int first = 0;
    if (fixed) {
        while (first < count && !at<int>(previous[first], 0x14)) {
            next[first] = previous[first];
            ++first;
        }
        if (first < count) fixed = first;
    }
    if (first < count) {
        views::invoke(0x514eef, tree, previous[first]);
        // Unchanged tracks stay at the front. The original reverse order of
        // changed tracks determines the insertion order in the region tree.
        int front = first, back = count;
        for (int i = first; i < count; ++i) {
            P track = previous[i];
            if (at<int>(track, 0x14)) next[--back] = track;
            else {
                next[front++] = track;
                views::invoke(0x515ffc, tree, context, at<P>(track, 4));
                ++fixed;
            }
        }
        for (int i = back; i < count; ++i) {
            views::invoke(0x513fdf, next[i]);
            views::invoke(0x515ffc, tree, context, at<P>(next[i], 4));
        }
    } else {
        struct { unsigned reserved; P limits; } owner{0, scene + 0x130};
        views::invoke(0x514eef, tree, &owner);
    }
    at<int>(scene, 0x1c4) = at<int>(tree, 0x34);
    at<int>(scene, 0x1c8) = at<int>(tree, 0x40);
    at<int>(scene, 0x1cc) = at<int>(tree, 0x4c);
    at<int>(scene, 0x1d0) = at<int>(tree, 0x64);
    at<int>(scene, 0x1d4) = at<int>(tree, 0x58);
    for (int i = 0; i < at<int>(scene, 0x48); ++i)
        views::invoke(0x515ffc, tree, context, at<P *>(scene, 0x8c)[i]);
}
}

extern "C" int __fastcall AdvanceSceneTexture(AnimationBlocks::Stream *stream, void *,
                                               const unsigned char *levels, int count)
{
    if (count <= 0 || !stream->header || stream->header->frames <= 1) return 0;
    P displayView = at<P>(gameAbi::slot(gameSlot::scene), 0x114);
    int pitch = 0;
    stream->pixels = views::dispatch<P>(displayView, 0x4c, stream->texture, &pitch);
    if (!stream->pixels) return int(stream->number)-1;
    for (int i = 0; i < count; ++i) {
        if (stream->number >= stream->header->frames) stream->number = 0;
        if (!stream->number)
            stream->current = reinterpret_cast<const unsigned char *>(stream->header) + 64;
        int bytes = ReadAnimationFrame(stream->current, stream, levels);
        if (!bytes) break;
        stream->current += bytes < 0 ? -bytes : bytes;
        if (bytes < 0 && !(stream->flags & 8))
            views::dispatch(displayView, 0x54, stream->texture, stream->palette, 256);
        ++stream->number;
    }
    views::dispatch(displayView, 0x50, stream->texture);
    return int(stream->number)-1;
}

extern "C" int __fastcall ClassifySceneBounds(P tree, void *, mesh::Vertex low, mesh::Vertex high)
{
    float x = (low.x + high.x)*0.5f, y = (low.y + high.y)*0.5f, z = (low.z + high.z)*0.5f;
    float extent = std::max(high.x-low.x, std::max(high.y-low.y, high.z-low.z));
    float radius = float(extent * 1.73 / 2.0);
    auto planes = at<pose::Plane *>(tree, 0x7c);
    bool inside = true;
    for (int i = 0; i < 5; ++i) {
        const auto &p = planes[i];
        float distance = float(double(p.y)*y + double(p.z)*z + double(p.x)*x - p.distance);
        if (distance < -radius) return 0;
        if (distance <= radius) inside = false;
    }
    return inside ? 1 : -1;
}
