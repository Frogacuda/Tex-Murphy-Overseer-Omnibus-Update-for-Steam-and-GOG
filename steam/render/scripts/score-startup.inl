extern "C" unsigned __stdcall OpenScoreOutput(unsigned short *handle);

extern "C" int __cdecl InitializeScore()
{
    auto &active = *game<unsigned short *>(0x53a88c);
    if (active) return 0;
    // The worker selects HQ music, a MIDI port or silent timing on startup.
    auto &error = *game<unsigned *>(0x53a888);
    error = OpenScoreOutput(game<unsigned short *>(0x563950));
    active = error == 0;
    return error ? 1 : 0;
}
