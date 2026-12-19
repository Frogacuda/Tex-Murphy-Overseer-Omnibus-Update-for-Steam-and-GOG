#include "../session/runtime.inl"
// The puzzle is a 640x480 dialog. The original cursor rectangle uses
// exclusive right/bottom edges, inset by 15 logical pixels.
// Only service input, sent focus changes and paints during the synchronous
// voice. Dispatching thread timers here re-enters the unfinished dialog.
extern "C" DWORD WINAPI InstructionClock()
try
{
    MsgWaitForMultipleObjectsEx(0, nullptr, idleInterval(), QS_INPUT | QS_PAINT | QS_SENDMESSAGE,
                                MWMO_INPUTAVAILABLE);
    MSG msg{};
    for (int count = 0; count < 64 &&
         PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE | PM_QS_INPUT | PM_QS_PAINT | PM_QS_SENDMESSAGE); ++count)
    {
        if (msg.message == WM_QUIT)
        {
            PostQuitMessage(int(msg.wParam));
            break;
        }
        if (display && msg.hwnd == display->window &&
            ((msg.message >= WM_MOUSEFIRST && msg.message <= WM_MOUSELAST) ||
             (msg.message >= WM_KEYDOWN && msg.message <= WM_DEADCHAR)))
        {
            moveLockedCursor(msg);
            continue;
        }
        DispatchMessageA(&msg);
    }
    if (display && display->cursorDirty)
        display->paintUI();
    return GetTickCount();
}
OV_FAILURE(GetTickCount())
