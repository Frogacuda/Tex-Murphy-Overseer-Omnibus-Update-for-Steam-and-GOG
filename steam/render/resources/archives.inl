// The game owns each packed file record and its optional directory.
#pragma pack(push, 1)
struct ArchiveRecord
{
    char drive, flags, name[13], directory[271], date[20], time[20];
    void *index;
    int attributes, count, references;
    HFILE handle;
    int length;
    unsigned char extended;
};
#pragma pack(pop)
static_assert(sizeof(ArchiveRecord) == 0x15f && offsetof(ArchiveRecord, handle) == 0x156);
static_assert(offsetof(ArchiveRecord, index) == 0x146 && offsetof(ArchiveRecord, date) == 0x11e);
static int finishArchive(P owner, ArchiveRecord *file, bool removeFile);

extern "C" int __fastcall CloseArchive(P owner, void *, ArchiveRecord *file)
try
{
    return finishArchive(owner, file, false);
}
OV_FAILURE(0)
extern "C" int __fastcall DeleteArchive(P owner, void *, ArchiveRecord *file)
try
{
    return finishArchive(owner, file, true);
}
OV_FAILURE(0)
