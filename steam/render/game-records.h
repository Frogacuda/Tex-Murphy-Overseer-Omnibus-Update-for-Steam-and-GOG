#pragma once
#include "../game-abi.h"
#include "../game-addresses.h"

// Non-owning views. The host can replace these records when loading a
// session, so resolve the slot at use time and never cache its address.
namespace gameView {
using gameAbi::Record;

// Mirrors the host-visible fields of WinMan in ui/window-layout.h.
struct Windows {
    int quit;
    Record root, focus, netFocus, capture, keyboardFocus;
    int captureChildExclude;
    Record screen, video;
    unsigned char reserved24[0x94-0x24];
    Record timers;
    int userExitKey;
    int (__cdecl *taskSwitch)();
    Record captionFont, dialogTexture, checkbox, radio;
    int monkey;
    Record dialogFont;
    int centerX, centerY;
    int bounds[4];
    unsigned displayBits;
    Record cursor;
};
static_assert(offsetof(Windows, root)==4 && offsetof(Windows, focus)==8);
static_assert(offsetof(Windows, capture)==0x10 && offsetof(Windows, screen)==0x1c);
static_assert(offsetof(Windows, video)==0x20 && offsetof(Windows, timers)==0x94);
static_assert(offsetof(Windows, userExitKey)==0x98 && offsetof(Windows, captionFont)==0xa0);
static_assert(offsetof(Windows, cursor)==0xd4 && sizeof(Windows)==0xd8);

inline Windows &windows(Record manager) { return gameAbi::at<Windows>(manager,0); }

inline Windows &windows() { return windows(gameAbi::slot(gameSlot::windows)); }

// Settings are byte-packed in both the active and pending menu records.
// Keep the integer flags and raw levels intact when copying a profile.
#pragma pack(push,1)
struct Preferences {
    unsigned char reserved00[0x21];
    int effectsMuted;
    unsigned char reserved25[8];
    int voiceLevel;
    unsigned char reserved31[0x81-0x31];
    int musicLevel, musicMuted;
    unsigned char reserved89[0x101-0x89];
    int masterLevel, masterMuted;
    unsigned char reserved109[0x169-0x109];
    int subtitles;
};
#pragma pack(pop)
static_assert(offsetof(Preferences,effectsMuted)==0x21 && offsetof(Preferences,voiceLevel)==0x2d);
static_assert(offsetof(Preferences,musicLevel)==0x81 && offsetof(Preferences,musicMuted)==0x85);
static_assert(offsetof(Preferences,masterLevel)==0x101 && offsetof(Preferences,masterMuted)==0x105);
static_assert(offsetof(Preferences,subtitles)==0x169);
inline Preferences &preferences(Record config) { return gameAbi::at<Preferences>(config,0); }
inline Preferences &preferences() { return preferences(gameAbi::slot(gameSlot::settings)); }
}
