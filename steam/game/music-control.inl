#include "music-control.h"

extern "C" __declspec(noinline) void StartSongControl()
{
    if (musicEnabled) {
        beginMusic(songHandle);
        branchPending = playingBranch = 0;
    }
}

extern "C" void PauseSongControl()
{
    if (musicEnabled) pauseMusic(songHandle, 1);
}

extern "C" void ResumeSongControl()
{
    if (musicEnabled) resumeMusic(songHandle);
}

extern "C" void ReleaseSongControl()
{
    if (musicEnabled) {
        stopMusic(songHandle);
        unloadMusic(songHandle);
        songLoaded = 0;
    }
}

extern "C" void ReloadSong()
{
    if (musicEnabled) selectMusic(songNumber);
}

extern "C" int SongFinishedControl()
{
    return musicEnabled && musicEnded(songHandle);
}

extern "C" void ReacquireMidi()
{
    // Leave the request pending when the device is still unavailable.
    if (!musicEnabled || !deviceReleased || acquireMusic() != 0) return;
    if (restartOnAcquire) {
        selectMusic(songNumber);
        StartSongControl();
        restartOnAcquire = 0;
    }
    deviceReleased = 0;
}

extern "C" void ApplySongBranch()
{
    if (!songLoaded) return;
    branchMusic(songHandle, requestedBranch);
    branchDelay = branchPending = 0;
    playingBranch = requestedBranch;
    branchRequested = 0;
}

void ScriptMachine::Opcode4B()
{
    branchDelay = branchStart = branchPending = 0;
    StartSongControl();
}

struct AudioPause {
    unsigned depth;
    int restart;
};
extern "C" AudioPause audioPause;

// Menus can nest. Only the outermost transition changes the playing score.
extern "C" void SuspendGameAudio()
{
    if (audioPause.depth == 0) {
        if (objectService) objectService->pauseAll();
        if (SongFinishedControl()) audioPause.restart = 0;
        else {
            ReleaseSongControl();
            audioPause.restart = 1;
        }
    }
    ++audioPause.depth;
}

extern "C" void RestoreGameAudio()
{
    if (int(audioPause.depth) <= 0 || --audioPause.depth != 0) return;
    if (audioPause.restart) {
        ReloadSong();
        StartSongControl();
    }
    if (objectService) objectService->resumeAll();
}

extern "C" void ResetGameAudio()
{
    if (int(audioPause.depth) <= 0) return;
    if (objectService) objectService->reset();
    audioPause = {};
}

extern "C" unsigned char branchAcknowledged;
extern "C" unsigned short MidiBranchCallback(unsigned, unsigned, unsigned char event)
{
    if ((branchPending && !event) || (branchDelay && event == 2)) branchRequested = 1;
    if (event == 1) branchAcknowledged = 1;
    return 1;
}

extern "C" void handleSongCompletion();
extern "C" void dispatchSongEvents()
{
    if (branchRequested) ApplySongBranch();
    if (branchAcknowledged) handleSongCompletion();
}
