// The legacy OK handler reused the already muted effects gain for MIDI,
// and only checked master mute when starting individual sound cues.
int midiLevel(P settings)
{
    if (at<int>(settings, 0x105) || at<int>(settings, 0x85))
        return 0;
    return (std::clamp(at<int>(settings, 0x101), 0, 100) * std::clamp(at<int>(settings, 0x81), 0, 100) * 127 + 5000) /
           10000;
}
extern "C" void __cdecl MusicLevel(int)
try
{
    if (*game<unsigned short *>(0x53a88c))
        game<void(__stdcall *)(int)>(0x49e4f3)(midiLevel(config()));
}
OV_FAILURE_VOID
// The narration slot is reset on each attachment. Puzzle and interface
// callers start it directly, while room scripts can replace this default
// with their authored cue level. The mixer applies master gain separately.
float voiceLevel(P settings)
{
    return std::clamp(at<int>(settings, 0x2d), 0, 100) / 100.f;
}
void applyVoiceLevel(P mixer, P settings)
{
    game<void(__thiscall *)(P, int, float)>(0x4f2cee)(mixer, 10, voiceLevel(settings));
}
METHOD AttachNarration(P mixer, void *, P sample)
try
{
    int slot = game<int(__thiscall *)(P, P)>(0x4f21de)(mixer, sample);
    if (slot == 10)
        applyVoiceLevel(mixer, config());
    return slot;
}
OV_FAILURE(0)
METHOD SoundLevel(P mixer, void *, float gain)
try
{
    P settings = config();
    game<void(__thiscall *)(P, float)>(0x4f2b1f)(mixer, at<int>(settings, 0x105) ? 0.f : gain);
    applyVoiceLevel(mixer, settings);
    return 0;
}
OV_FAILURE(0)
