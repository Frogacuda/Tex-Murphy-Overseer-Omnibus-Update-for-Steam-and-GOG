#pragma once

extern "C" {
extern unsigned short musicEnabled;
extern unsigned short songHandle;
extern unsigned char playingBranch;
extern unsigned char branchPending;
extern unsigned char songLoaded;
extern unsigned songNumber;
extern unsigned char branchDelay;
extern unsigned char branchStart;
extern unsigned char deviceReleased;
extern unsigned char restartOnAcquire;
extern unsigned char requestedBranch;
extern unsigned char branchRequested;

void __stdcall beginMusic(unsigned);
void __stdcall pauseMusic(unsigned, unsigned);
void __stdcall resumeMusic(unsigned);
unsigned __stdcall stopMusic(unsigned);
void __stdcall unloadMusic(unsigned);
void selectMusic(unsigned);
int __stdcall musicEnded(unsigned);
int __stdcall acquireMusic();
void __stdcall branchMusic(unsigned, unsigned);
}
