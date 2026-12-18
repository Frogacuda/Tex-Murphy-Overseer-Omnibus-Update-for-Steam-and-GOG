extern "C" {
extern const int* groupRequirements[81];
extern const short groupAwards[], relatedClues[], openGroups[], completedGroups[];
extern unsigned char clueState[];

void discoverClue(int id);
void awardGroup(int group)
{
    for (int i=0; groupAwards[i]!=-1; ++i) {
        bool match=groupAwards[i]==group;
        while (groupAwards[++i]!=-1)
            if (match) discoverClue(groupAwards[i]);
    }
}

void updateClueGroups(int clue)
{
    for (int i=0; openGroups[i]!=-1; ++i) {
        bool match=openGroups[i]==clue;
        while (openGroups[++i]!=-1) {
            if (!match) continue;
            auto& state = lockedState[openGroups[i]];
            if (state!=2) state=1;
            itemStateChanged=1;
        }
    }
    for (int i=0; completedGroups[i]!=-1; ++i) {
        bool match=completedGroups[i]==clue;
        while (completedGroups[++i]!=-1) {
            if (!match) continue;
            auto& state = lockedState[completedGroups[i]];
            if (state!=2) state=2;
            itemStateChanged=1;
            awardGroup(i); // Original lookup uses the table position here.
        }
    }
}

void discoverClue(int id)
{
    bool score = id >= 0;
    if (!score) id = -id;
    if (!(clueState[id] & 1)) {
        clueState[id] |= 1;
        itemStateChanged=1;
        if (score) ++gameScore;
        updateClueGroups(id);
    }
    // Related clues are visited even when this clue was already recorded.
    for (int i=0; relatedClues[i]!=-1; i+=2)
        if (relatedClues[i]==id) discoverClue(relatedClues[i+1]);
}
}

struct ClueGroups { void check(); };
void ClueGroups::check()
{
    for (int i=0;i<81;++i) {
        if (lockedState[i]!=1) continue;
        auto* requirement=groupRequirements[i];
        if (!requirement) continue;
        while (*requirement!=-1 && (clueState[*requirement]&1)) ++requirement;
        if (*requirement==-1) {
            lockedState[i]=2;
            itemStateChanged=1;
            awardGroup(i);
        }
    }
}

#pragma pack(push,1)
struct TextView {
    char prefix[0x191];
    char* text;
    char gap[0x25a-0x195];
    int id;
    void LoadText();
};
#pragma pack(pop)
void TextView::LoadText()
{
    char buffer[1024];
    gameResources->GetString(9000+id,buffer,sizeof(buffer));
    unsigned length=0;
    while (buffer[length]) ++length;
    text=static_cast<char*>(allocateGameObject(length+2));
    __movsb(reinterpret_cast<unsigned char*>(text),reinterpret_cast<unsigned char*>(buffer),length+1);
}

extern "C" {
    extern const short clueUnlocks[];
    void unlockClueGroups(int clue)
    {
        for (int i=0; clueUnlocks[i]!=-1; ++i) {
            bool match=clueUnlocks[i]==clue;
            while (clueUnlocks[++i]!=-1) {
                if (!match) continue;
                auto& state=lockedState[clueUnlocks[i]];
                if (state!=2) state=1;
                itemStateChanged=1;
            }
        }
    }
}
