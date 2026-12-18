void ScriptMachine::Opcode40()
{
    int index = lists()->GetWord(ReadWord());
    if (index != -1) sceneActions->selectObject(index);
}

void ScriptMachine::clearSceneFlag()
{
    sceneActions->setFlag(lists()->GetSecondByte(*cursor++), 0);
}

void ScriptMachine::setSceneFlag()
{
    sceneActions->setFlag(lists()->GetSecondByte(*cursor++), 1);
}

void ScriptMachine::beginSceneObject()
{
    sceneActions->beginObject(lists()->GetThirdByte(*cursor++));
}

void ScriptMachine::Opcode45()
{
    int index = lists()->GetWord(ReadWord());
    if (index != -1) sceneActions->enableObject(index);
}

void ScriptMachine::Opcode44()
{
    int index = lists()->GetWord(ReadWord());
    if (index != -1) sceneActions->disableObject(index);
}

void ScriptMachine::endSceneObject()
{
    sceneActions->endObject(lists()->GetThirdByte(*cursor++));
}

void ScriptMachine::Opcode7D()
{
    sceneActions->applyPoint(savedScenePoint);
}

void ScriptMachine::readMoveRegion()
{
    // Legacy pan and distance calculations never reached an audio output.
    // Consume the mode, coordinates and radius to preserve script alignment.
    cursor += 7;
}

void ScriptMachine::OpcodeA6()
{
    screenService->show(*cursor++);
}

void ScriptMachine::Opcode90()
{
    sceneActions->refresh();
}

void ScriptMachine::Opcode53()
{
    objectService->reset();
}

void ScriptMachine::dispatchDefault()
{
    dispatch(14, 0, 0);
}

#pragma pack(push, 1)
struct ScenePointState {
    char reserved[0x1390];
    short x, y, z;
    char gap[6];
    short first;
    unsigned second, third;
    int readPoint();
    void setZ(short);
    int setFirst(short);
    int setSecond(short);
    int setThird(short);
};
#pragma pack(pop)

int ScenePointState::readPoint() { return sceneActions->readPoint(&x); }

void ScenePointState::setZ(short value)
{
    z = value;
    sceneActions->applyPoint(&x);
}

int ScenePointState::setFirst(short value)
{
    first = value;
    return sceneActions->setFirst(value);
}

int ScenePointState::setSecond(short value)
{
    second = unsigned(value) << 12;
    return sceneActions->setSecond(value);
}

int ScenePointState::setThird(short value)
{
    third = unsigned(value) << 12;
    return sceneActions->setThird(value);
}

void ScriptMachine::setLevel()
{
    int slot = ReadWord();
    int level = static_cast<short>(ReadWord());
    int object = lists()->GetWord(slot);
    if (level == 1) level = sceneActions->level(object) / 2;
    sceneActions->setLevel(object, level);
}

void ScriptMachine::setInterval()
{
    int slot = ReadWord();
    int duration = ReadWord() * 100;
    sceneActions->setInterval(lists()->GetWord(slot), duration);
}

void ScriptMachine::setValue()
{
    int slot = ReadWord();
    int value = static_cast<short>(ReadWord());
    sceneActions->setValue(lists()->GetWord(slot), value);
}

void ScriptMachine::setMidpoint()
{
    int object = lists()->GetWord(ReadWord());
    sceneActions->setValue(object, sceneActions->level(object) / 2);
}

void ScriptMachine::branchOnObject()
{
    int object = lists()->GetWord(ReadWord());
    branchIf(object != -1 && sceneActions->testObject(object));
}

void ScriptMachine::branchOnFrame()
{
    int index = lists()->GetThirdByte(*cursor++);
    int frame = ReadWord();
    branchIf(sceneActions->frame(index) == frame);
}

void ScriptMachine::branchOnPlayback()
{
    int index = lists()->GetThirdByte(*cursor++);
    branchIf(sceneActions->testPlayback(index) != 0);
}

void ScriptMachine::configureTrack()
{
    int index = lists()->GetThirdByte(*cursor++);
    sceneActions->setTrackValue(index, *cursor++);
    sceneActions->updateTrack(index);
}

void ScriptMachine::setTrackPair()
{
    int first = *cursor++;
    sceneActions->setTrackPair(first, *cursor++);
}

void ScriptMachine::stopTrack()
{
    sceneActions->stopTrack(lists()->GetThirdByte(*cursor++));
}
