struct FileDate { short year; unsigned char month, day; };
struct FileTime { unsigned char hour, minute; };
struct ResourcePath {
    char path[256];
    void Append(int, int);
};
struct CuePair { short id, cue; };
struct CueLookupTable { void playMatching(int); };
struct ProgressEntry { void mark(int); };

extern "C" {
    int formatFields(char*, const char*, ...);
    extern char datePattern[], timePattern[], numberPattern[], pathSlash[];
    extern char resourceFolders[][31];
    extern CuePair cuePairs[];
    extern short awardList[];
    extern unsigned drawingKey;
}

extern "C" int formatDate(char* text, const FileDate* date)
{
    return formatFields(text, datePattern, date->month + 1, date->day, date->year % 100);
}

extern "C" int formatTime(char* text, const FileTime* time)
{
    int hour = time->hour % 12;
    return formatFields(text, timePattern, hour ? hour : 12, time->minute, time->hour < 12 ? 'A' : 'P');
}

void ResourcePath::Append(int folder, int number)
{
    char* dest = path;
    while (*dest) ++dest;
    const char* name = resourceFolders[folder];
    while ((*dest++ = *name++) != 0) {}
    if (number == -1) return;
    dest[-1] = pathSlash[0];
    name = resourceFolders[folder];
    while ((*dest++ = *name++) != 0) {}
    char suffix[16];
    formatFields(suffix, numberPattern, number);
    --dest;
    const char* next = suffix;
    while ((*dest++ = *next++) != 0) {}
}

void CueLookupTable::playMatching(int id)
{
    for (auto* entry = cuePairs; entry->id != -1; ++entry)
        if (entry->id == id) playScriptCue(entry->cue);
}

void ProgressEntry::mark(int id)
{
    if (stateFlags[id] & 4) return;
    stateFlags[id] |= 4;
    itemStateChanged = 1;
    playerServices.adjustList(id, awardList);
}

extern "C" void EnableDrawingKey(CanvasKeying* canvas)
{
    canvas->key = drawingKey;
    canvas->flags |= 8;
    reinterpret_cast<Canvas*>(canvas)->rasterMode((canvas->flags >> 4) & 15, -1);
}
