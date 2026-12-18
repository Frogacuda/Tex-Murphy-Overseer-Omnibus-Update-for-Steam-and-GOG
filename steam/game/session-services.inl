extern "C" {
    void* GameAlloc(unsigned);
    void ReleaseBlock(void*);
}

extern "C" void* allocateGameObject(unsigned size) { return GameAlloc(size); }
extern "C" void freeGameObject(void* block) { ReleaseBlock(block); }

struct ProfileNames {
    char prefix[0x4df];
    char first[0x6a], second[0x6a];
    int match();
};

int ProfileNames::match()
{
    return compareMember(first, second) == 0;
}

struct ScriptSelection {
    int selectEntry(unsigned offset, int mode);
    void runSelected();
    void syncPosition();
    int selectAndRun(unsigned offset);
};

int ScriptSelection::selectAndRun(unsigned offset)
{
    if (!selectEntry(offset + 2, 1)) return 0;
    runSelected();
    return 1;
}

// These objects live in static game storage. Their lifetime is managed
// by the startup and shutdown lists in the game data.
struct SessionObject {
    void createSequence();
    void releaseClip();
    void createPlayer();
    void readPoint();
    void stop();
    void changeItem(int, int);
};
extern "C" {
    extern SessionObject sequenceStorage, clipStorage, playerStorage;
    void initializeSequence() { sequenceStorage.createSequence(); }
    void shutdownClip() { clipStorage.releaseClip(); }
    void initializePlayer() { playerStorage.createPlayer(); }
}
