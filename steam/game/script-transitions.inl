struct ChannelValues {
    unsigned short current[32], saved[32];
    unsigned char changed[32];
};
extern "C" {
    extern ChannelValues channelState;
    extern unsigned channelRevision;
    extern unsigned char sceneLookup[], sceneStatus;
    void applySection();
}

void ScriptMachine::branchInsideRectangle()
{
    short x1 = ReadSignedWord();
    short y1 = ReadSignedWord();
    short x2 = ReadSignedWord();
    short y2 = ReadSignedWord();
    auto* target = ReadAddress();
    if (x1 > x2) { short t = x1; x1 = x2; x2 = t; }
    if (y1 > y2) { short t = y1; y1 = y2; y2 = t; }
    if (sceneX >= x1 && sceneX <= x2 && sceneY >= y1 && sceneY <= y2)
        cursor = target;
}

void ScriptMachine::dispatchSceneAction()
{
    unsigned actionCode = *cursor++;
    unsigned id = *cursor++;
    cursor += 2; // Both forms reserve two additional bytes.
    if (actionCode == 2) sceneActions->defaultAction(id);
}

void ScriptMachine::applyMusicSection()
{
    unsigned group = *cursor++;
    unsigned section = *cursor++;
    if (!group || group > 10 || section >= 10) return;
    musicGroup = static_cast<unsigned char>(group - 1);
    requestedBranch = static_cast<unsigned char>(10 * musicGroup + section);
    applySection();
}

void ScriptMachine::readSceneStatus()
{
    sceneStatus = sceneLookup[scriptWords[0]];
}

void ScriptMachine::setChannel()
{
    unsigned index = *cursor++;
    unsigned short value = ReadWord();
    channelState.current[index] = value;
    channelState.saved[index] = value;
    channelState.changed[index] = 1;
    ++channelRevision;
}

struct SessionScript {
    unsigned reserved[2], flags;
    void resume();
    void restart();
};

static __forceinline ScriptSelection* currentSelection()
{
    return reinterpret_cast<ScriptSelection*>(scriptOptions);
}

void SessionScript::resume()
{
    if (scriptOptions->hasCursor()) {
        unsigned char saved = scriptOptions->stopFlag();
        currentSelection()->selectEntry(1, 1);
        currentSelection()->runSelected();
        scriptOptions->stopFlag() = saved;
    }
    if (itemStateChanged) playerStorage.stop();
}

void SessionScript::restart()
{
    if (pointState[0]) {
        sceneActions->drawRoom(0, 0);
        playerStorage.readPoint();
    }
    flags |= 4;
    if (scriptOptions->hasCursor()) {
        currentSelection()->selectEntry(1, 1);
        currentSelection()->runSelected();
    }
    currentSelection()->syncPosition();
    if (itemStateChanged) playerStorage.stop();
}
