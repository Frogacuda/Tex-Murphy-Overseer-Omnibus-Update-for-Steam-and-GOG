extern "C" unsigned char profileBytes[256];

void ScriptMachine::addProfileByte()
{
    unsigned index = *cursor++;
    profileBytes[index] = static_cast<unsigned char>(profileBytes[index] + *cursor++);
    playerServices.saveProfile();
}

void ScriptMachine::setProfileByte()
{
    unsigned index = *cursor++;
    profileBytes[index] = *cursor++;
    playerServices.saveProfile();
}

void ScriptMachine::branchProfileDifferent()
{
    unsigned index = *cursor++;
    branchIf(profileBytes[index] != *cursor++);
}

void ScriptMachine::branchProfileEqual()
{
    unsigned index = *cursor++;
    branchIf(profileBytes[index] == *cursor++);
}

void ScriptMachine::branchWithinRadius()
{
    // Preserve the script engine's signed comparison of 32-bit products.
    unsigned dx = ReadSignedWord() - sceneX;
    unsigned dy = ReadSignedWord() - sceneY;
    unsigned radius = ReadWord();
    branchIf(static_cast<int>(dx * dx + dy * dy) < static_cast<int>(radius * radius));
}
