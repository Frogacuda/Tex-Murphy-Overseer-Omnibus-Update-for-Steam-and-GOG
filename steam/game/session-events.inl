#include "session-events.h"

extern "C" unsigned char sessionRunning;
struct ContextHelp { void showTopic(); };
struct PromptEvent { void notify(int, int); };
struct CursorDialog : Dialog { void runHidden(); };
struct RoomTransition {
    unsigned char pending;
    void enter();
    void restore();
    void updateItems();
};

// The packed scene state stores the mode immediately before the room number.
void ContextHelp::showTopic()
{
    const auto mode = reinterpret_cast<unsigned char*>(pointState)[5];
    gameHelp->show(reinterpret_cast<Window*>(this), mode ? 150 : 30);
}

void RoomTransition::enter()
{
    roomEntry->enter(pointState[3], 0, 0);
    roomEntry->mark();
    pending = 0;
}

void RoomTransition::restore()
{
    if (!reinterpret_cast<unsigned char*>(pointState)[5] && pointState[0]) {
        sceneActions->drawRoom(0, 0);
        playerStorage.readPoint();
    }
}

void RoomTransition::updateItems()
{
    if (scriptBytes[0] & 1) {
        playerStorage.changeItem(125, 2);
        playerStorage.changeItem(126, 1);
    }
}

extern "C" void finishSessionAudio()
{
    if (sessionRunning) playerStorage.stop();
    if (objectService) {
        objectService->pauseAll();
        objectService->control9();
    }
    releaseMidiDrivers();
}

void CursorDialog::runHidden()
{
    windowManager->pointer()->hideOnce(1);
    DoModal();
    windowManager->pointer()->showOnce();
}

void StripDrag::finish()
{
    endStripDrag();
    if (!dragging) return;
    dragging = 0;
    draw();
    windowManager->selectStripCursor(5);
}

void PromptEvent::notify(int, int)
{
    reinterpret_cast<MessageHost*>(windowManager->Root())->message(promptText, promptTitle, 2);
}

int FocusPanel::activate()
{
    setup();
    child->ownerDraw();
    auto window = reinterpret_cast<Window*>(this);
    windowManager->capturePanel(window, 1);
    return window->SetFocus();
}
