struct MemberBuffer {
    unsigned char* data;
    int read(char*, char*);
};
struct ScriptMember {
    unsigned char prefix[16];
    unsigned char* program;
    int read(char*, char*);
};
struct Picture {
    unsigned char* data;
    int Load(char*, char*);
};
struct ObjectFrames {
    void load(void*, char*, int);
    void loadAll(char*, char*, int);
};
struct PuzzleFrames {
    void load(void*, char*, int);
    void loadRange(char*, char*, int, int);
};

extern "C" {
    extern unsigned long picturePose[7];
    extern char* memberArchive;
    char* upperName(char*);
}

// These two callers report whether the archive opened. The script and
// member consumers handle the resulting data pointer independently.
static __forceinline int readMember(char* path, char* name, unsigned char** out)
{
    void* file = packReader->open(path, 0);
    if (!file) return 0;
    packReader->extract(file, name, out);
    packReader->closeStream(reinterpret_cast<int>(file));
    return 1;
}

int MemberBuffer::read(char* path, char* name) { return readMember(path, name, &data); }
int ScriptMember::read(char* path, char* name) {
    int ok = readMember(path, name, &program);
    translation::script(ok ? name : nullptr);
    return ok;
}

int Picture::Load(char* path, char* name)
{
    void* file = packReader->open(path, 0);
    if (!file) return 0;
    if (packReader->extract(file, name, &data) == -1) return 0;
    packReader->closeStream(reinterpret_cast<int>(file));
    __movsd(reinterpret_cast<unsigned long*>(data + 8), picturePose, 7);
    return 1;
}

void ObjectFrames::loadAll(char* path, char* pattern, int count)
{
    void* file = packReader->open(path, 0);
    for (int i = 0; i < count; ++i) {
        char name[20];
        formatFields(name, pattern, i);
        load(file, name, i);
    }
    packReader->closeStream(reinterpret_cast<int>(file));
}

void PuzzleFrames::loadRange(char* path, char* pattern, int count, int first)
{
    void* file = packReader->open(path, 0);
    for (int i = first; i < first + count; ++i) {
        char name[20];
        formatFields(name, pattern, i);
        load(file, name, i);
    }
    packReader->closeStream(reinterpret_cast<int>(file));
}

extern "C" int hasArchiveMember(char* name)
{
    if (!name) return 0;
    void* file = packReader->open(memberArchive, 0);
    if (!file) return 0;
    int found = packReader->locate(file, upperName(name)) != -1;
    packReader->closeStream(reinterpret_cast<int>(file));
    return found;
}

struct FontIntensity {
    void* tables[8];
    unsigned users;
};
struct WorkBuffers {
    void* primary;
    unsigned reserved[9];
    unsigned ownsExtra;
    void* second;
    unsigned gap[2];
    void* extra;
    unsigned tail[6];
    void* last;
};

extern "C" {
    extern FontIntensity fontIntensity;
    extern WorkBuffers workBuffers;
}

extern "C" void ReleaseFontIntensityTables(int force)
{
    if (fontIntensity.users == 1 || force) {
        for (auto& table : fontIntensity.tables) {
            if (table) releaseStorage(table);
            table = nullptr;
        }
    }
    --fontIntensity.users;
}

extern "C" void releaseWorkBuffers()
{
    if (workBuffers.ownsExtra) releaseStorage(workBuffers.extra);
    releaseStorage(workBuffers.last);
    releaseStorage(workBuffers.second);
    releaseStorage(workBuffers.primary);
}
