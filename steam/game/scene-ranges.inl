extern "C" {
    extern short sceneX, sceneY, sceneBase;
    extern int floorFixed, ceilingFixed;
    extern int channelItems[10];
}

void ScriptMachine::branchOnValue()
{
    const int object = lists()->GetWord(ReadWord());
    if (object == -1) { cursor += 4; return; }
    int value = ReadWord();
    branchIf(sceneActions->objectValue(object) == value);
}

void ScriptMachine::branchInRange()
{
    const int object = lists()->GetWord(ReadWord());
    // This opcode skips only the two bounds on a failed lookup.
    if (object == -1) { cursor += 4; return; }
    int low = ReadWord();
    int high = ReadWord();
    if (low > high) { int temp = low; low = high; high = temp; }
    int value = sceneActions->objectValue(object);
    branchIf(value >= low && value <= high);
}

void ScriptMachine::branchWrapped()
{
    const int object = lists()->GetWord(ReadWord());
    if (object == -1) { cursor += 6; return; }
    int value = sceneActions->objectValue(object);
    int start = ReadWord();
    int end = ReadWord();
    branchIf(start <= end ? value >= start && value <= end
                          : value >= start || value <= end);
}

void ScriptMachine::branchAboveObjectHeight()
{
    const int object = lists()->GetWord(ReadWord());
    if (object == -1) { cursor += 4; return; }
    short height = ReadSignedWord();
    short point[3];
    sceneActions->objectPoint(object, point);
    branchIf(point[2] > height);
}

void ScriptMachine::branchInBox()
{
    const int object = lists()->GetWord(ReadWord());
    if (object == -1) { cursor += 14; return; }
    int left = ReadSignedWord(), right = ReadSignedWord();
    int below = ReadSignedWord(), above = ReadSignedWord();
    int back = ReadSignedWord(), front = ReadSignedWord();
    short p[3];
    sceneActions->objectPoint(object, p);
    // Script operands are X, height, Y. Boundary points are outside.
    branchIf(p[0] - left < sceneX && sceneX < p[0] + right &&
             p[2] - below < sceneHeight && sceneHeight < p[2] + above &&
             p[1] - back < sceneY && sceneY < p[1] + front);
}

void ScriptMachine::lowerCeiling()
{
    int object = lists()->GetWord(ReadWord());
    if (object == -1) { cursor += 4; return; }
    int clearance = ReadSignedWord(), step = ReadSignedWord();
    short point[3];
    sceneActions->objectPoint(object, point);
    short ceiling = short(ceilingFixed >> 12);
    if (point[2] - clearance < ceiling) {
        ceiling = short(ceiling - step);
        playerServices.setCeiling(ceiling);
        if (sceneHeight > ceiling) playerServices.setHeight(ceiling);
    }
}

// Floor and ceiling store twelve fractional bits. Preserve setter order
// since each call can update the scene state read by the next one.
void ScriptMachine::lowerScene()
{
    int delta = ReadSignedWord();
    playerServices.setFloor(short((floorFixed >> 12) - delta));
    playerServices.setCeiling(short((ceilingFixed >> 12) - delta));
    playerServices.setBase(short(sceneBase - delta));
    playerServices.setHeight(short(sceneHeight - delta));
}

void ScriptMachine::raiseScene()
{
    int delta = ReadSignedWord();
    playerServices.setCeiling(short((ceilingFixed >> 12) + delta));
    playerServices.setFloor(short((floorFixed >> 12) + delta));
    playerServices.setBase(short(sceneBase + delta));
    playerServices.setHeight(short(sceneHeight + delta));
}

void ScriptMachine::resetItemChannels()
{
    int item = lists()->GetFirstByte(*cursor++);
    for (int i = 0; i < 10; ++i) {
        if (channelItems[i] == item) {
            reinterpret_cast<ChannelBank*>(objectService)->resetChannel(i);
            channelItems[i] = -1;
        }
    }
}

void ScriptMachine::setPose()
{
    short pose[14];
    pose[0] = ReadSignedWord();
    pose[2] = ReadSignedWord();
    pose[1] = ReadSignedWord();
    pose[4] = ReadSignedWord();
    pose[3] = pose[5] = pose[6] = -1;
    pose[7] = pose[8] = pose[9] = pose[10] = pose[11] = pose[12] = -1;
    pose[13] = 0;
    sceneActions->setPose(pose);
}
