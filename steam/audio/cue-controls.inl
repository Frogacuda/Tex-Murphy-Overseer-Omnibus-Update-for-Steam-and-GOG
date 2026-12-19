bool puzzleCueActive(Record mixer, int index)
try
{
    PlaybackLock guard(mixer);
    auto slot = reinterpret_cast<cues::Bank *>(mixer)->lookup(index);
    return slot && (slot->state == cues::playing || slot->state == cues::paused);
}
OV_FAILURE(false)

extern "C" void __fastcall StartCue(Record mixer, void *, int index)
try
{
    PlaybackLock guard(mixer);
    reinterpret_cast<cues::Bank *>(mixer)->start(index, CueOps{mixer});
}
OV_FAILURE_VOID
extern "C" void __fastcall StopCue(Record mixer, void *, int index)
try
{
    PlaybackLock guard(mixer);
    CueOps{mixer}.stop(index);
}
OV_FAILURE_VOID
extern "C" void __fastcall ResetCue(Record mixer, void *, int index)
try
{
    PlaybackLock guard(mixer);
    reinterpret_cast<cues::Bank *>(mixer)->reset(index, CueOps{mixer});
}
OV_FAILURE_VOID
extern "C" void __fastcall MasterGain(Record mixer, void *, float gain)
try
{
    PlaybackLock guard(mixer);
    reinterpret_cast<cues::Bank *>(mixer)->setMaster(gain, applyGain);
}
OV_FAILURE_VOID
extern "C" void __fastcall CueGain(Record mixer, void *, int index, float gain)
try
{
    PlaybackLock guard(mixer);
    reinterpret_cast<cues::Bank *>(mixer)->setGain(index, gain, applyGain);
}
OV_FAILURE_VOID
extern "C" void __fastcall PauseAllCues(Record mixer, void *)
try
{
    PlaybackLock guard(mixer);
    cues::all(cues::pause, [&](unsigned i) { client<Control>(0x4f26ed)(mixer, i); });
}
OV_FAILURE_VOID
extern "C" void __fastcall ResumeAllCues(Record mixer, void *)
try
{
    PlaybackLock guard(mixer);
    cues::all(cues::resume, [&](unsigned i) { client<Control>(0x4f27da)(mixer, i); });
}
OV_FAILURE_VOID
extern "C" void __fastcall StopAllCues(Record mixer, void *)
try
{
    PlaybackLock guard(mixer);
    cues::all(cues::stop, [&](unsigned i) { client<Control>(0x4f258e)(mixer, i); });
}
OV_FAILURE_VOID
