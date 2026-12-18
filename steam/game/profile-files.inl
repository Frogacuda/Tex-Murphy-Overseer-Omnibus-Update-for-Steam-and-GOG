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
    if (gameFile()->read(file,prefix,0x112)==-1) return 0;
    offsets=static_cast<int*>(allocateGameObject(4*offsetCount));
    gameFile()->read(file,offsets,4*offsetCount);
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
    auto* f=packReader->open(examArchive,0);
    if (!f) return 0;
    signed char header[8];
    gameFile()->read(f,header,8);
    bool valid=*reinterpret_cast<short*>(header+1)>index;
    if (valid) {
        gameFile()->seek(f,index*20,1);
        gameFile()->read(f,record,20);
        current=index;
    }
    packReader->closeStream(int(f));
    return valid;
}
