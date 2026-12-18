// PuzzleModule passes two cdecl arguments. Each constructor consumes
// only the low words selected by the script action.
namespace puzzleLaunch {
enum Argument { None, ScriptWord, Pattern = 2, Briefing = 3, ModeTwo, Scene, Choice, Playback };

template<unsigned Size, unsigned Flag, Argument Mode>
static void open(unsigned argument, unsigned second, unsigned construct, unsigned run, unsigned destroy)
{
    static_assert(Flag < Size, "Dialog status must fit in its frame");
    alignas(4) unsigned char dialog[Size];
    const unsigned value = Mode == Pattern || Mode == Briefing ? unsigned(Mode) : argument & 0xffff;
    const unsigned extra = Mode == Choice ? (value ? 19 : 0) : second & 0xffff;
#ifdef TEST_DIALOG_LAUNCH
    if (Mode == Playback) scriptBytes[0] = 0;
    if (Mode == None || Mode == Playback) dialogStart(dialog, 0);
    else if (Mode == Scene || Mode == Choice) dialogStartPair(dialog, 0, value, extra);
    else dialogStartWith(dialog, 0, value);
    auto show = [](void* self) {
        if (Mode != Playback) return dialogRun(self, 0);
        playDialog(self, 0);
        if (scriptBytes[0] == 1) {
            windowManager->pointer()->hideOnce(1);
            scheduleScriptEvent(2000, 0);
            windowManager->pointer()->showOnce();
        }
    };
    auto close = [](void* self) { dialogFinish(self, 0); };
#else
    auto base = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    using Method = void (__thiscall*)(void*);
    using Constructor = void (__thiscall*)(void*, unsigned);
    using PairConstructor = void (__thiscall*)(void*, unsigned, unsigned);
    auto* result = base + (0x5677f7 - 0x400000);
    if (Mode == Playback) *result = 0;
    auto show = [base, run, result](void* self) {
        reinterpret_cast<Method>(base + (run - 0x400000))(self);
        if (Mode == Playback && *result == 1) {
            auto cursor = [base]() {
                auto* manager = *reinterpret_cast<unsigned char**>(base + (0x53e83c - 0x400000));
                return *reinterpret_cast<void**>(manager + 0xd4);
            };
            reinterpret_cast<Constructor>(base + (0x4d4373 - 0x400000))(cursor(), 1);
            using Schedule = void (__cdecl*)(int, int);
            reinterpret_cast<Schedule>(base + (0x41f39e - 0x400000))(2000, 0);
            reinterpret_cast<Method>(base + (0x4d39c1 - 0x400000))(cursor());
        }
    };
    auto close = reinterpret_cast<Method>(base + (destroy - 0x400000));
    if (Mode == None || Mode == Playback) reinterpret_cast<Method>(base + (construct - 0x400000))(dialog);
    else if (Mode == Scene || Mode == Choice) reinterpret_cast<PairConstructor>(base + (construct - 0x400000))(dialog, value, extra);
    else reinterpret_cast<Constructor>(base + (construct - 0x400000))(dialog, value);
#endif
    // Only a completed constructor arms the cleanup. A failed status
    // suppresses the modal operation but still owns the dialog.
#if defined(TEST_DIALOG_LAUNCH) && !defined(TEST_DIALOG_UNWIND)
    // The freestanding comparison binary has no SEH runtime.
    if ((Mode != ModeTwo || value == 2) && !dialog[Flag]) show(dialog);
    close(dialog);
#else
    __try {
        if ((Mode != ModeTwo || value == 2) && !dialog[Flag]) show(dialog);
    } __finally {
        close(dialog);
    }
#endif
}
}

#define DIALOG(name, va, size, flag, mode, ctor, run, dtor) \
    extern "C" void __cdecl name(unsigned argument, unsigned second) { \
        puzzleLaunch::open<size, flag, puzzleLaunch::mode>(argument, second, ctor, run, dtor); \
    }
#include "dialogs.inc"
#undef DIALOG
