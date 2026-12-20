// These script banks have byte-sized indices, unlike the general word-indexed
// variable bank. A conditional branch consumes two bytes before the target.
extern "C" {
    extern unsigned char state2E[], state5C[], state5D[], state42[], lockedState[];
    extern unsigned char scoreMode, musicGroup, availableBranches[100];
}

void ScriptMachine::Opcode2E()
{
    unsigned index = *cursor++;
    branchIf(state2E[index] == *cursor++);
}

void ScriptMachine::Opcode5C()
{
    unsigned index = *cursor++;
    branchIf(state5C[index] == *cursor++);
}

void ScriptMachine::Opcode5D()
{
    unsigned index = *cursor++;
    branchIf(state5D[index] == *cursor++);
}

void ScriptMachine::Opcode42()
{
    unsigned index = *cursor++;
    branchIf(state42[index] == *cursor++);
}


void ScriptMachine::storeUnlockedFlags()
{
    auto& entry = state5D[*cursor++];
    if (entry & 2) {
        ++cursor;
        return;
    }
    entry = *cursor++;
    itemStateChanged = 1;
}

void ScriptMachine::storeUnlockedValue()
{
    auto& entry = lockedState[*cursor++];
    unsigned char value = *cursor++;
    if (entry != 2) entry = value;
    // This bank requests an update even for a locked entry.
    itemStateChanged = 1;
}

void ScriptMachine::awardModeScore()
{
    if (scoreMode != 1) {
        ++cursor;
        return;
    }
    gameScore += static_cast<signed char>(*cursor++);
    itemStateChanged = 1;
}

// Scripts number music groups from one. Each group has ten possible
// sections, and the first two are candidates when entering a group.
void ScriptMachine::chooseMusicGroup()
{
    unsigned char next = static_cast<unsigned char>(*cursor++ - 1);
    if (next >= 10 || next == musicGroup) return;
    unsigned section = next * 10;
    if (availableBranches[section] != 1) {
        if (availableBranches[section + 1] != 1) return;
        ++section;
    }
    musicGroup = next;
    playingBranch = requestedBranch = static_cast<unsigned char>(section);
    branchPending = branchDelay = 1;
}

static __forceinline bool chooseSection(unsigned char section)
{
    if (musicGroup >= 10 || section >= 10) return false;
    unsigned base = musicGroup * 10;
    if (availableBranches[base + section] == 1) {
        requestedBranch = static_cast<unsigned char>(base + section);
    } else if (section == 0 || section == 8 || section == 9) {
        musicGroup = 0;
        requestedBranch = section;
    } else {
        requestedBranch = static_cast<unsigned char>(base + 1);
    }
    return true;
}

void ScriptMachine::queueMusicBranch()
{
    if (chooseSection(*cursor++)) branchPending = 1;
}

void ScriptMachine::startMusicBranch()
{
    if (chooseSection(*cursor++)) branchStart = 1;
}

void ScriptMachine::delayMusicBranch()
{
    if (chooseSection(*cursor++)) branchDelay = 1;
}

extern "C" void handleSongCompletion()
{
    if (!songLoaded || musicEnded(songHandle)) return;
    if (playingBranch % 10 >= 8) {
        ReleaseSongControl();
    } else if (branchStart) {
        // chooseSection already included the group in the requested index.
        branchStart = 0;
        playingBranch = requestedBranch;
        branchMusic(songHandle, playingBranch);
    } else {
        unsigned base = 10u * musicGroup;
        // An empty group must not trap the scene thread in the random draw.
        unsigned candidate = 1;
        while (candidate <= 7 && base + candidate < sizeof(availableBranches) &&
               availableBranches[base + candidate] != 1) ++candidate;
        if (candidate <= 7 && base + candidate < sizeof(availableBranches)) {
            do {
                candidate = gameRandom() % 10;
            } while (!candidate || candidate > 7 || base + candidate >= sizeof(availableBranches) ||
                     availableBranches[base + candidate] != 1);
            playingBranch = static_cast<unsigned char>(base + candidate);
            branchMusic(songHandle, playingBranch);
        }
    }
    branchPending = branchAcknowledged = 0;
}
