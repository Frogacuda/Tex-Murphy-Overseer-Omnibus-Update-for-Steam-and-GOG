// The death script resets the game before the enclosing room update returns.
// A dirty update must never replace the last playable save with title state.
namespace
{
bool hasSaveScene(P state)
{
    // A conversation can start before the player enters any room.
    return at<unsigned short>(state, state[0x105] ? 0x103 : 0x100) != 0;
}
template<class Read>
int readScene(P state, int flags, Read read)
{
    // Probe the payload too, since the original header check accepts a reset
    // game. Keep the live game intact on a failed read or a cancelled resume.
    unsigned char staged[0x200b];
    memcpy(staged, state, sizeof staged);
    int result = read(staged, flags | 2);
    state[0x200a] = staged[0x200a]; // Preserve the legacy version error flag.
    if (result != 0 || !hasSaveScene(staged))
        return -1;
    if (flags & 2)
    {
        memcpy(state + 0x100, staged + 0x100, 0x1f00);
        at<int>(state,0x2006)=1;
    }
    return 0;
}
}
METHOD ReadScene(P state, void *, char *name, P header, int flags)
try
{
    return readScene(state, flags, [&](P staged, int mode) {
        return game<gameAbi::Method<int, char *, P, int>>(0x4917d6)(staged, name, header, mode);
    });
}
OV_FAILURE(-1)
METHOD WriteScene(P state, void *, char *name, char *description)
try
{
    if (!hasSaveScene(state))
        return -1;
    return game<gameAbi::Method<int, char *, char *>>(0x491a9a)(state, name, description);
}
OV_FAILURE(-1)
