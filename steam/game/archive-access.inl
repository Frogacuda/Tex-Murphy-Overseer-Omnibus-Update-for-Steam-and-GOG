#include "archive-access.h"

int FontArchiveReader::Position(FontArchiveFile* file)
{
    return file ? archiveSeek(file->handle, 0, 1) : -1;
}

int FontArchiveReader::Read(FontArchiveFile* file, void* out, int count)
{
    if (!file) return -1;
    Position(file);
    return archiveRead(file->handle, out, count);
}

int FontArchiveReader::Write(FontArchiveFile* file, const void* data, int count)
{
    if (!file) return -1;
    int written = archiveWrite(file->handle, data, count);
    return written == count ? written : -1;
}

int FontArchiveReader::Seek(FontArchiveFile* file, int offset, int origin)
{
    if (!file) return -1;
    int pos = archiveSeek(file->handle, offset, origin);
    return pos != -1 && Position(file) == pos ? pos : -1;
}

int FontArchiveReader::Measure(FontArchiveFile* file)
{
    if (!file) return -1;
    int end = archiveSeek(file->handle, 0, 2);
    if (end != -1) archiveSeek(file->handle, 0, 0);
    return end;
}

int FontArchiveReader::FindMember(FontArchiveFile* file, const char* name, int* length)
{
    if (!file || !file->directory) return -1;
    *length = 0;
    for (int i = 0; i < file->memberCount; ++i) {
        auto entry = file->directory + i;
        if (compareMember(name, entry->name)) continue;
        int end = i + 1 == file->memberCount ? file->length : entry[1].offset;
        // The next directory offset includes the 55-byte per-member header.
        *length = int(unsigned(end) - entry->offset - 55);
        return entry->offset;
    }
    return -1;
}

int FontArchiveReader::SeekMember(FontArchiveFile* file, const char* name)
{
    int size;
    int offset = FindMember(file, name, &size);
    return offset == -1 ? -1 : Seek(file, offset, 0);
}

struct RasterLockOwner {
    void Retain();
    void Release();
};

void RasterLockOwner::Retain()
{
    if (int(rasterUsers) > rasterHighWater) rasterHighWater = int(rasterUsers);
    if (!rasterUsers) {
        createRasterLock(rasterLockA);
        createRasterLock(rasterLockB);
    }
    ++rasterUsers;
}

void RasterLockOwner::Release()
{
    if (!--rasterUsers) {
        deleteRasterLock(rasterLockA);
        deleteRasterLock(rasterLockB);
    }
}
