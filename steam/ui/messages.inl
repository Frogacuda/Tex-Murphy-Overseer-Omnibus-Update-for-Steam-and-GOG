#include "messages.h"

int CursorPresentation::HideLevel() { return hideLevel; }

#pragma pack(push, 1)
struct RetailSelectionHistory {
    int stream;
    char prefix[11];
    unsigned offsetCount;
    char reserved[0x116-0x13];
    int* offsets;
    char gap[6];
    unsigned short selection;
    char label[256];
    char* recordData;
    unsigned char active;
    char reserved227[4];
    int history[50];
    int position, count;

    int open();
    void close();
    void closeIfActive();
    void insert(int);
    int readLabel(int, char*);
    char* getLabel();
    char* getValue();
    int getSelection();
    int previous();
    int next();
    int at(int);
};
#pragma pack(pop)
static_assert(sizeof(RetailSelectionHistory) == 0x2fb);

char* RetailSelectionHistory::getLabel() { return label; }
char* RetailSelectionHistory::getValue() { return recordData; }
int RetailSelectionHistory::getSelection() { return selection; }
int RetailSelectionHistory::previous() { return position < 1 ? -1 : history[--position]; }
int RetailSelectionHistory::next() { return position < -1 || position >= count-1 ? -1 : history[++position]; }
int RetailSelectionHistory::at(int index) { return index >= 0 && index < count ? history[index] : -1; }

void WinMan::ClearKeyboardMessages(Window* window) { drainKeyboardMessagesA(window); }
void WinMan::ClearMouseMessages(Window* window) { drainMouseMessagesA(window); }

void WindowTimers::Pause(Window* window, int id) { SetPaused(window, id, 1); }
void WindowTimers::Unpause(Window* window, int id) { SetPaused(window, id, 0); }

// Both parameter orders are part of the window manager interface.
void WinMan::KillTimer(Window* window, int id) { timers->Kill(window, id); }
void WinMan::KillTimer(int id, Window* window) { timers->Kill(window, id); }
void WinMan::PauseTimer(Window* window, int id) { timers->Pause(window, id); }
void WinMan::PauseTimers(Window* window, int id) { timers->Pause(window, id); }
void WinMan::UnpauseTimers(Window* window, int id) { timers->Unpause(window, id); }
int WinMan::SetTimer(Window* window, int id, int interval) { return timers->Set(window, id, interval); }
int WinMan::SetTimer(int interval, int id, Window* window) { return timers->Set(window, id, interval); }

void WinMan::UnpauseTimer(Window* window, int id) { timers->Unpause(window, id); }

void RetailSelectionHistory::closeIfActive()
{
    if (active) close();
}
