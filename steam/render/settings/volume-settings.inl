// The legacy OK handler reused the already muted effects gain for MIDI,
// and only checked master mute when starting individual sound cues.
int midiLevel(P settings)
{
    if (gameView::preferences(settings).masterMuted || gameView::preferences(settings).musicMuted)
        return 0;
    return (std::clamp(gameView::preferences(settings).masterLevel, 0, 100) * std::clamp(gameView::preferences(settings).musicLevel, 0, 100) * 127 + 5000) /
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
    return std::clamp(gameView::preferences(settings).voiceLevel, 0, 100) / 100.f;
}
void applyVoiceLevel(P mixer, P settings)
{
    game<gameAbi::Method<void, int, float>>(0x4f2cee)(mixer, 10, voiceLevel(settings));
}
METHOD AttachNarration(P mixer, void *, P sample)
try
{
    int slot = game<gameAbi::Method<int, P>>(0x4f21de)(mixer, sample);
    if (slot == 10)
        applyVoiceLevel(mixer, config());
    return slot;
}
OV_FAILURE(0)
METHOD SoundLevel(P mixer, void *, float gain)
try
{
    P settings = config();
    game<gameAbi::Method<void, float>>(0x4f2b1f)(mixer, gameView::preferences(settings).masterMuted ? 0.f : gain);
    applyVoiceLevel(mixer, settings);
    return 0;
}
OV_FAILURE(0)
