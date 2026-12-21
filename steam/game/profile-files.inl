extern "C" {
extern char gameDirectory[], saveDirectory[], profileExtension[], loadParent[], saveParent[];
extern char tempSave[], tempParent[], examArchive[];
extern int (__stdcall *eraseSave)(const char*);
}
struct GameFile {
    int read(void*,void*,int);
    int write(void*,const void*,int);
    int seek(void*,int,int);
};
static __forceinline GameFile* gameFile() { return reinterpret_cast<GameFile*>(packReader); }

struct PlayerProfile {
    unsigned char version;
    char name[255];
    int load(char*, unsigned char*, int);
    int Save();
    void cleanup();
};
void PlayerProfile::cleanup()
{
    if (!switchDirectory(gameDirectory)) {
        eraseSave(tempSave);
        switchDirectory(tempParent);
    }
}
int PlayerProfile::load(char* name, unsigned char* out, int flags)
{
    if ((flags&1) && switchDirectory(saveDirectory)) return -1;
    int status=-1;
    if (auto* f=packReader->open(name,0)) {
        if (gameFile()->read(f,out,256)==256 && *out==1) status=0;
        packReader->closeStream(int(f));
    }
    if (flags&1) switchDirectory(loadParent);
    return status;
}
int PlayerProfile::Save()
{
    if (switchDirectory(saveDirectory)) return -1;
    char path[40];
    int n=0;
    while (name[n]) {
        path[n]=name[n];
        ++n;
    }
    __movsb(reinterpret_cast<unsigned char*>(path+n),reinterpret_cast<unsigned char*>(profileExtension),5);
    auto* f=packReader->open(path,32);
    gameFile()->write(f,this,256);
    packReader->closeStream(int(f));
    switchDirectory(saveParent);
    return 0;
}
int RetailSelectionHistory::open()
{
    if (active) return 1;
    // The filename immediately follows the history header.
    auto* file=packReader->open(this+1,0);
    stream=int(file);
    if (!file) return 0;
    // Only expose a complete directory. A cancelled or failed open can be retried.
    if (gameFile()->read(file,prefix,0x112)!=0x112 || !offsetCount || offsetCount>0x1fffffff) {
        packReader->closeStream(stream);
        return 0;
    }
    const int bytes=int(sizeof(int)*offsetCount);
    offsets=static_cast<int*>(allocateGameObject(bytes));
    if (!offsets || gameFile()->read(file,offsets,bytes)!=bytes) {
        if (offsets) freeGameObject(offsets);
        offsets=nullptr;
        packReader->closeStream(stream);
        return 0;
    }
    active=1;
    return 1;
}
#pragma pack(push,1)
struct ExamTable {
    char prefix[0x306];
    int current;
    unsigned char record[20];
    int load(int);
};
#pragma pack(pop)
int ExamTable::load(int index)
{
    if (index < 0) return 0;
    auto* f=packReader->open(examArchive,0);
    if (!f) return 0;
    unsigned char header[8]{}, next[sizeof record];
    auto* reader = gameFile();
    bool valid = reader->read(f,header,sizeof header) == sizeof header &&
                 index < (header[1] | header[2] << 8) &&
                 (header[3] | header[4] << 8) == sizeof record &&
                 reader->seek(f,index * int(sizeof record),1) != -1 &&
                 reader->read(f,next,sizeof next) == sizeof next;
    if (valid) {
        memcpy(record,next,sizeof next);
        current=index;
    }
    packReader->closeStream(int(f));
    return valid;
}
