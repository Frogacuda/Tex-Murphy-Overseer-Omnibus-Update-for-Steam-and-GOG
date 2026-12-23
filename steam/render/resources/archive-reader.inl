namespace archives
{
using views::invoke;
struct Lock {
    CRITICAL_SECTION &section;
    explicit Lock(P owner) : section(at<CRITICAL_SECTION>(owner, 0x22)) { EnterCriticalSection(&section); }
    ~Lock() { LeaveCriticalSection(&section); }
};

static bool split(const char *path, ArchiveRecord &record)
{
    if (!path || !*path) return false;
    char full[288];
    char *name = nullptr;
    DWORD size = GetFullPathNameA(path, sizeof(full), full, &name);
    if (!size || size >= sizeof(full) || !name || full[1] != ':') return false;
    // Keep the last 12 characters in the DOS name field for long names.
    // Joining both fields must always reproduce the complete path.
    if (strlen(name) >= sizeof(record.name)) name = full + size - (sizeof(record.name) - 1);
    size_t prefix = name - (full + 2);
    if (prefix >= sizeof(record.directory)) return false;
    record.drive = full[0];
    memcpy(record.directory, full + 2, prefix);
    record.directory[prefix] = 0;
    memcpy(record.name, name, strlen(name) + 1);
    return true;
}

static ArchiveRecord *locate(P owner, const ArchiveRecord &key, bool identity)
{
    auto file = invoke<ArchiveRecord *>(0x4a0ed3, owner);
    int last = invoke<int>(0x4a0f55, owner);
    for (int i = 0; file && i <= last; ++i) {
        if (identity ? file == &key :
            ((file->drive | 32) == (key.drive | 32) &&
             !_stricmp(file->directory, key.directory) && !_stricmp(file->name, key.name)))
            return file;
        file = invoke<ArchiveRecord *>(0x4a0e19, owner);
    }
    return nullptr;
}

static void discard(P owner, ArchiveRecord *file)
{
    invoke(0x4a0c19, owner);
    puzzle::Bank{}.free(reinterpret_cast<P>(file));
}

static ArchiveRecord *insert(P owner, const ArchiveRecord &record)
{
    P storage = views::allocate(sizeof(record));
    if (!storage) return nullptr;
    memcpy(storage, &record, sizeof(record));
    if (!invoke<unsigned char>(0x4a09d2, owner, storage)) {
        puzzle::Bank{}.free(storage);
        return nullptr;
    }
    return reinterpret_cast<ArchiveRecord *>(storage);
}

static void timestamps(ArchiveRecord &file, const char *path)
{
    WIN32_FIND_DATAA data{};
    HANDLE search = FindFirstFileA(path, &data);
    if (search == INVALID_HANDLE_VALUE) return;
    FindClose(search);
    file.attributes = data.dwFileAttributes;
    WORD date{}, time{};
    if (!FileTimeToDosDateTime(&data.ftLastWriteTime, &date, &time)) return;
    std::snprintf(file.date, sizeof(file.date), "%2d/%2d/%4d", (date >> 5) & 15, date & 31, 1980 + (date >> 9));
    std::snprintf(file.time, sizeof(file.time), "%02d:%02d:%02d", time >> 11, (time >> 5) & 63, (time & 31) * 2);
}

#pragma pack(push, 1)
struct Header {
    char magic[4];
    unsigned char metadata[6];
    short entries;
    unsigned char reserved[12];
    unsigned char compressed;
    int length, stored;
    unsigned char extra[9];
    char name[12];
    unsigned char encoding;
};
#pragma pack(pop)
static_assert(sizeof(Header) == 55 && offsetof(Header, length) == 25);

static bool readIndex(P owner, ArchiveRecord *file)
{
    Header header{};
    int got = invoke<int>(gameEntry::readStream, owner, file, &header, sizeof(Header));
    if (invoke<int>(gameEntry::seekStream, owner, file, 0, 0) != 0) return false;
    file->extended = !memcmp(header.magic, "MDmd", 4);
    if (!file->extended && memcmp(header.magic, "LSls", 4)) return true;
    if (got != sizeof(Header)) return false;
    int start = file->extended ? 122 : 55;
    if (memcmp(header.name, "~INDEX~     ", 12))
        return invoke<int>(gameEntry::seekStream, owner, file, 55, 0) == 55;
    int bytes = header.entries * 17;
    if (bytes < 0 || bytes > file->length - start) return false;
    if (!bytes) return true;
    if (invoke<int>(gameEntry::seekStream, owner, file, start, 0) != start) return false;
    file->index = views::allocate(bytes);
    if (!file->index || invoke<int>(gameEntry::readStream, owner, file, file->index, bytes) != bytes) return false;
    file->count = header.entries;
    return invoke<int>(gameEntry::seekStream, owner, file, 0, 0) == 0;
}
}

static int finishArchive(P owner, ArchiveRecord *file, bool removeFile)
{
    using namespace archives;
    if (!file) return -1;
    Lock lock(owner);
    if (!locate(owner, *file, true)) return -1;
    if (!removeFile && file->references > 1) {
        --file->references;
        return 0;
    }
    char path[288];
    if (removeFile)
        std::snprintf(path, sizeof(path), "%c:%s%s", file->drive, file->directory, file->name);
    if (_lclose(file->handle) == HFILE_ERROR) return -1;
    if (file->index) puzzle::Bank{}.free(static_cast<P>(file->index));
    discard(owner, file);
    return removeFile && !DeleteFileA(path) ? -1 : 0;
}

extern "C" int __fastcall CloseAllArchives(P owner, void *)
{
    archives::Lock lock(owner);
    while (auto file = views::invoke<ArchiveRecord *>(0x4a0ed3, owner)) {
        file->references = 1;
        if (finishArchive(owner, file, false)) return -1;
    }
    return 0;
}

extern "C" ArchiveRecord *__fastcall OpenGameArchive(P owner, void *, const char *path, int mode)
{
    using namespace archives;
    ArchiveRecord record{};
    if (!split(path, record)) return nullptr;
    Lock lock(owner);
    if (auto file = locate(owner, record, false)) {
        ++file->references;
        return file;
    }
    HFILE handle = mode & 0x20 ? _lcreat(path, 0) : _lopen(path, mode);
    if (handle == HFILE_ERROR) return nullptr;
    record.handle = handle;
    record.references = 1;
    record.length = invoke<int>(0x49f6d4, owner, &record);
    timestamps(record, path);
    if (record.length >= 0 && readIndex(owner, &record))
        if (auto file = insert(owner, record)) return file;
    if (record.index) puzzle::Bank{}.free(static_cast<P>(record.index));
    _lclose(handle);
    return nullptr;
}

extern "C" P __fastcall InitArchiveReader(P owner, void *, unsigned short flags)
{
    views::invoke<P>(0x4a0920, owner);
    P tag = at<P>(owner, 0x10) = views::allocate(4);
    if (tag) memcpy(tag, "DBS", 4);
    at<unsigned short>(owner, 0x18) = flags;
    at<P>(owner, 0x1a) = views::allocate(0x2040);
    at<P>(owner, 0x1e) = views::allocate(0x8c00);
    InitializeCriticalSection(&at<CRITICAL_SECTION>(owner, 0x22));
    return owner;
}

extern "C" int __fastcall ReadArchiveMember(P owner, void *, ArchiveRecord *file, const char *name, P *out)
{
    using namespace archives;
    if (!file || !name || !out) return -1;
    Lock lock(owner);
    int available{};
    int start = invoke<int>(0x49f35a, owner, file, name, &available);
    if (start < 0 || invoke<int>(gameEntry::seekStream, owner, file, start, 0) != start) return -1;
    Header header{};
    if (invoke<int>(gameEntry::readStream, owner, file, &header, 55) != 55 || header.length < 0) return -1;
    // FindMember subtracts the standard header. MDmd adds 67 bytes.
    int extra = file->extended ? 67 : 0;
    int payload = header.compressed == 1 ? header.stored : header.length;
    if (available < extra || payload < 0 || payload > available - extra) return -1;
    if (file->extended) {
        if (invoke<int>(gameEntry::seekStream, owner, file, 67, 1) < 0) return -1;
        header.encoding = 0;
    }
    P buffer = at<P>(owner, 0x1a), dictionary = at<P>(owner, 0x1e);
    if (!buffer || !dictionary) return -1;
    bool allocated = !*out;
    // US DVD RMAP ends after the two byte lists. Only the original archive
    // needs the extra terminator. Earlier DVD patches expanded it on disk.
    const bool retailRoom = file->length == 16204 && file->count == 33 &&
                            !_stricmp(file->name, "RMAP.LS");
    // Picture::Load reuses RecordBuffer's 2048-byte room workspace.
    if (retailRoom && (header.compressed || header.length > 2048 - 2)) return -1;
    if (allocated) *out = views::allocate(header.length + (retailRoom ? 2 : 0));
    if (!*out) return -1;
    bool ok;
    if (header.compressed == 1) {
        using Decode = int(__cdecl *)(int, int, P, P, P, P, int, int, int);
        auto &source = *game<ArchiveRecord **>(0x5697e0);
        source = file;
        ok = game<Decode>(0x4a110b)(file->handle, header.stored, *out, buffer, dictionary,
                                   nullptr, 0, 0, header.encoding) != 0;
        source = nullptr;
    } else {
        ok = invoke<int>(gameEntry::readStream, owner, file, *out, header.length) == header.length;
    }
    if (ok && retailRoom) {
        memset(*out + header.length, 0xff, 2);
        header.length += 2;
    }
    if (ok && (!_stricmp(file->name, "RMAP.LS") || !_stricmp(file->name, "CMAP.LS")))
        ok = sceneMaps::valid(*out, header.length, _stricmp(file->name, "RMAP.LS") == 0);
    if (!ok && allocated) {
        puzzle::Bank{}.free(*out);
        *out = nullptr;
    }
    return ok ? header.length : -1;
}
