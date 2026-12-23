bool Resource32::originalLabel(int id, char* buffer)
{
    return status && loadString(module, id, buffer, 256) != 0;
}

extern "C" {
// A range ending at -1 runs through the last consecutive resource ID.
extern const char missingLabel[];
static __forceinline bool loadLabel(int id, char* buffer)
{
    gameResources->GetString(id, buffer, 256);
    const char* marker = missingLabel;
    while (*buffer == *marker) {
        if (!*buffer) return false;
        ++buffer;
        ++marker;
    }
    return true;
}

int copyLabels(int id, int last, char* dest, int capacity, int* used)
{
    int first = id;
    *used = 0;
    char buffer[256];
    for (; last == -1 || id <= last; ++id) {
        if (!loadLabel(id, buffer)) break;
        int length = 0;
        while (buffer[length]) ++length;
        if (*used + length >= capacity) {
            // Notes and documents use a shared fixed-size buffer. If the
            // combined translation overflows, keep the full English clue.
            if (translation::active() && ((first>=300 && first<400) ||
                                          (first>=7200 && first<8000))) {
                *used = 0;
                if (capacity>0) dest[0]=0;
                for (id=first; last==-1 || id<=last; ++id) {
                    if (!gameResources->originalLabel(id,buffer)) break;
                    length=0;
                    while (buffer[length]) ++length;
                    if (*used+length>=capacity) break;
                    __movsb(reinterpret_cast<unsigned char*>(dest+*used),
                        reinterpret_cast<unsigned char*>(buffer),length+1);
                    *used+=length;
                }
            }
            break;
        }
        __movsb(reinterpret_cast<unsigned char*>(dest+*used),
            reinterpret_cast<unsigned char*>(buffer), length+1);
        *used += length;
    }
    return id;
}
int labelBytes(int id, int last)
{
    int total = 0;
    char buffer[256];
    for (; last == -1 || id <= last; ++id) {
        if (!loadLabel(id, buffer)) break;
        for (auto* p = buffer; *p; ++p) ++total;
    }
    return total;
}
}
