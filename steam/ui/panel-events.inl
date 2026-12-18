#include "panel-events.h"

void MoveOverlay::refreshIfActive()
{
    if (active) refreshOverlay();
}

void MoveOverlay::draw()
{
    quad->ShiftDraw(x, y);
}

void ModalWindow::resumeIfReady(int, int)
{
    if (phase == 3) Resume(1, 1);
}

void PuzzleTiles::checkSelection(void** sender)
{
    if (*sender == control) select(1, 3);
}

void PuzzleTiles::paintAndClose()
{
    PaintTiles();
    if (!remaining) EndDialog(0);
}

void ScorePanel::onEvent(PanelEvent* event)
{
    if (event->id == 0xa8d) Paint();
}

void PanelSelection::reset()
{
    selection = -2;
    if (visible) refresh(0, -1);
}

void RoomOverlay::onInput(int, int)
{
    if (active) update();
}

void StatusBadge::show() { draw(1); }

void Box::press(int x, int y)
{
    // The original gate is the right edge of the ninth hit region.
    if (!regions[8].right) return;
    int selected = Find(x, y);
    if (stage >= 3 || selected >= 0) choose(selected);
}

void OwnerControl::update(int requested)
{
    if (requested) draw(static_cast<char>(state));
}

void ToggleBoard::onCommand(int command)
{
    if (!command) {
        toggled ^= 1;
        refresh(-1);
    }
}

int MovieDevice::close(int id)
{
    return kind == 1 ? closeMovieDevice(id) : 0;
}

extern "C" void initializeRegions()
{
    constructRegions();
    registerRegions();
}

extern "C" void initializeState()
{
    constructState();
    registerState();
}
