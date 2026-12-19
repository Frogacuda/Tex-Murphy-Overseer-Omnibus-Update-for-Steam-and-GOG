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
    auto session = reinterpret_cast<Session *>(mixer);
    if (!session || !session->enabled) return;
    Guard lock(session->engine->out.lock);
    reinterpret_cast<cues::Bank *>(mixer)->setMaster(gain, applyGain);
}
OV_FAILURE_VOID
extern "C" void __fastcall CueGain(Record mixer, void *, int index, float gain)
try
{
    PlaybackLock guard(mixer);
    auto session = reinterpret_cast<Session *>(mixer);
    if (!session || !session->enabled) return;
    Guard lock(session->engine->out.lock);
    reinterpret_cast<cues::Bank *>(mixer)->setGain(index, gain, applyGain);
}
OV_FAILURE_VOID
extern "C" void __fastcall PauseAllCues(Record mixer, void *)
try
{
    PlaybackLock guard(mixer);
    cues::all(cues::pause, [&](unsigned i) { game<Control>(audioEntry::pause)(mixer, i); });
}
OV_FAILURE_VOID
extern "C" void __fastcall ResumeAllCues(Record mixer, void *)
try
{
    PlaybackLock guard(mixer);
    cues::all(cues::resume, [&](unsigned i) { game<Control>(audioEntry::resume)(mixer, i); });
}
OV_FAILURE_VOID
extern "C" void __fastcall StopAllCues(Record mixer, void *)
try
{
    PlaybackLock guard(mixer);
    cues::all(cues::stop, [&](unsigned i) { game<Control>(audioEntry::stop)(mixer, i); });
}
OV_FAILURE_VOID
