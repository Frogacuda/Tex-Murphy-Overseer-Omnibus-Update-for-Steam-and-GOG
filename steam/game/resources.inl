// A supplied module belongs to the caller. Font user counts are separate
// from the cache entries so a later request can reuse a released font.
class Resource32 {
    void* module;
    int borrowedModule, status;
    Font* fonts[8];
    AAFont* aaFonts[8];
    int fontUsers[8], aaFontUsers[8];
    unsigned long strings[16];
    int stringIndex;
public:
    Resource32(void* moduleHandle);
    Resource32(char*);
    char* GetString(int, char*, int);
    bool originalLabel(int, char*);
    unsigned char* readPixels(int, int*);
    unsigned char* GetTGA(int, int*);
    int GetStatus();
    void* dialog(int, int*);
    void FreeFont(Font*);
    void Delete_Font(Font*);
    void DeleteAllFonts(int);
    void ReleaseFont(Font*);
    void Delete_Font(AAFont*);
    void FreeFont(AAFont*);
};

Resource32::Resource32(void* moduleHandle)
    : module(moduleHandle), borrowedModule(1), status(moduleHandle != nullptr), stringIndex(0)
{
    __stosd(strings, 0, 16);
    for (int i = 0; i < 8; ++i) {
        fonts[i] = nullptr;
        aaFonts[i] = nullptr;
        fontUsers[i] = aaFontUsers[i] = 0;
    }
}

void Resource32::FreeFont(Font* font)
{
    if (!font) return;
    for (int i = 0; i < 8; ++i) {
        if (fonts[i] == font && fontUsers[i] > 0) {
            --fontUsers[i];
            return;
        }
    }
}

struct SceneAudioRecord {
    int first, second;
    SceneAudioRecord();
    ~SceneAudioRecord();
};

SceneAudioRecord::SceneAudioRecord() : first(0), second(0) {}
SceneAudioRecord::~SceneAudioRecord() {}

void Resource32::FreeFont(AAFont* font)
{
    if (!font) return;
    for (int i = 0; i < 8; ++i) {
        if (aaFonts[i] == font && aaFontUsers[i] > 0) {
            --aaFontUsers[i];
            return;
        }
    }
}

int Resource32::GetStatus() { return status; }
