#pragma once
#pragma pack(push, 1)
struct MemberHeader {
    char name[13];
    int offset;
};

struct FontArchiveFile {
    char reserved[0x146];
    MemberHeader* directory;
    int reserved14a, memberCount, references, handle, length;
};
#pragma pack(pop)

class FontArchiveReader {
public:
    int Read(FontArchiveFile*, void*, int);
    int Write(FontArchiveFile*, const void*, int);
    int FindMember(FontArchiveFile*, const char*, int*);
    int Seek(FontArchiveFile*, int, int);
    int SeekMember(FontArchiveFile*, const char*);
    int Position(FontArchiveFile*);
    int Measure(FontArchiveFile*);
};

using ArchiveSeek = int (__stdcall*)(int, int, int);
using ArchiveRead = int (__stdcall*)(int, void*, int);
using ArchiveWrite = int (__stdcall*)(int, const void*, int);
using RasterLockOp = void (__stdcall*)(void*);

extern "C" {
    extern ArchiveSeek archiveSeek;
    extern ArchiveRead archiveRead;
    extern ArchiveWrite archiveWrite;
    int compareMember(const char*, const char*);
    extern RasterLockOp createRasterLock, deleteRasterLock;
    extern unsigned char rasterLockA[], rasterLockB[];
    extern unsigned rasterUsers;
    extern int rasterHighWater;
}
