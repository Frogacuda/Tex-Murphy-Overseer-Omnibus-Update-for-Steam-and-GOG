#include "panel-actions.h"

#pragma pack(push, 1)
struct LabelEvent {
    char reserved[0x1c];
    unsigned command;
};

struct ActorPose {
    int variant,reserved[2],pose,gap[3],index;
    char pad[0x48-32];
    int frame;
    char rest[0x5d-0x4c];
    int offset;
    unsigned flags;
};

struct ActionCallbacks {
    void (__thiscall **entries)(ActionCallbacks*);
    void reset();
    void onDraw(int);
};

struct OptionalChild {
    unsigned char enabled;
    char reserved[0x22];
    struct Child {
        void (__thiscall **entries)(Child*, int);
    } *child;
    int notify();
};

struct LinkedValue {
    char reserved[0x38];
    struct Record {
        char reserved[0x10];
        unsigned value;
    } *record;
    unsigned read();
    int missing(unsigned);
};
#pragma pack(pop)

void PuzzleRows::processRows()
{
    for (int row = 0; row < count; ++row) processRow(row);
}

void PanelForwarder::forward(unsigned event) { process(event); }
void PanelForwarder::refreshState() { update(); }

void FocusActions::restoreName()
{
    restoreFocus();
    if (flags & 1) paintName();
}

void FocusActions::restoreBoard()
{
    restoreFocus();
    redrawBoard();
}

void CellActions::resetCells(unsigned)
{
    // Eight consecutive empty cells use the same signed -2 marker.
    for (int i = 0; i < 8; ++i) cells[i] = 0xfe;
    refresh(1);
}

void BoardScale::scaleBoard()
{
    initializeBoard();
    size /= 2;
}

void PuzzleSnapshot::savePiece()
{
    prepareSave();
    memcpy(destination, reinterpret_cast<char*>(this) + 0x1a23, 4);
}

void PuzzleSnapshot::saveDial()
{
    prepareSave();
    memcpy(destination, reinterpret_cast<char*>(this) + 0x120b, 4);
}

void SceneRefresh::refreshScene(unsigned)
{
    refreshArea(bounds[0], bounds[1], bounds[2], bounds[3]);
}

void LabelActions::onLabel(unsigned event)
{
    if (reinterpret_cast<LabelEvent*>(event)->command == 2501) {
        label.drawLabel(event);
    }
}

void PoseActions::activate(unsigned address)
{
    auto actor = reinterpret_cast<ActorPose*>(address);
    if (actor->pose == 0) {
        drawSprite(address);
        actor->flags &= ~2u;
        setPose(address, 1);
    }
}

void PoseActions::deactivate(unsigned address)
{
    if (reinterpret_cast<ActorPose*>(address)->pose == 1) {
        drawSprite(address);
        setPose(address, 0);
    }
}

void ChannelBank::resetChannels()
{
    for (int channel = 0; channel < 11; ++channel) resetChannel(channel);
}

void CameraActions::setCamera(float x, float y, float z)
{
    memcpy(position, &x, 4);
    memcpy(position + 1, &y, 4);
    memcpy(position + 2, &z, 4);
    updateCamera();
}

unsigned ToggleActions::toggle(unsigned)
{
    flags ^= 1;
    return toggleResult();
}

void ActionCallbacks::reset()
{
    entries[0xd4 / 4](this);
    auto state = reinterpret_cast<char*>(this);
    const int zero = 0, interval = 250;
    memcpy(state + 0x28e, &zero, 4);
    memcpy(state + 0x292, &interval, 4);
    memcpy(state + 0x2a2, &zero, 4);
}

void ActionCallbacks::onDraw(int) { entries[2](this); }

int OptionalChild::notify()
{
    if (!enabled) return 0;
    child->entries[3](child, 0);
    return 1;
}

unsigned LinkedValue::read() { return record->value; }
int LinkedValue::missing(unsigned) { return -1; }
