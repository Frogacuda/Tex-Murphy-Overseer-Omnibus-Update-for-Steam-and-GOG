#include "control-actions.h"

void ChoiceActions::drawAll()
{
    for (auto& choice : choices) drawChoice(reinterpret_cast<unsigned>(&choice));
}

void HoverActions::drawFront()
{
    front->ShiftDraw(x, y);
    setup();
}

void HoverActions::drawBack()
{
    back->ShiftDraw(x, y);
    setup();
}

void FrameActions::showFrame(unsigned event)
{
    auto words = reinterpret_cast<unsigned*>(event);
    auto frame = reinterpret_cast<FrameActions*>(words[0]);
    unsigned saved = style;
    style &= ~0x200u;
    frame->show(static_cast<char>(words[10]));
    style = saved;
}

void ScrollActions::sync()
{
    scroll->range(0, int(count - 1), visible);
    scroll->position(first);
}

void Entry::clearText()
{
    // The virtual getter returns the entry's writable edit buffer.
    *const_cast<char*>(GetText()) = 0;
    length = caret = anchor = 0;
    repaintEntry();
}

void Window::pressOwner(int, int)
{
    auto owner = reinterpret_cast<OwnerControl*>(this);
    if (!reinterpret_cast<int*>(this)[0x84 / 4]) return;
    CaptureFocus(0);
    owner->draw(4);
    parent->OnCommand(this, 101);
}

void Window::releaseOwner(int, int)
{
    if (!reinterpret_cast<int*>(this)[0x84 / 4]) return;
    parent->OnCommand(this, 102);
    reinterpret_cast<OwnerControl*>(this)->draw(2);
    ReleaseFocus();
}

void PoseActions::enterPose(unsigned address)
{
    auto actor = reinterpret_cast<ActorPose*>(address);
    if (actor->pose == 2 || actor->pose == 3) return;
    drawSprite(address);
    actor->flags &= ~2u;
    setPose(address, 2);
}

#pragma pack(push, 1)
struct ArrowActions {
    char reserved[0x1f9];
    unsigned char blocked;
    char gap[0x333 - 0x1fa];
    ActorPose* actor;
    void onArrow(int);
};
#pragma pack(pop)

void ArrowActions::onArrow(int key)
{
    if (!blocked && (key == 0x25 || key == 0x27) && actor->pose == 0)
        actor->flags &= ~2u;
}

void CameraTransform::reset(float x, float y, float z)
{
    world.identity();
    memcpy(world.data + 12, &x, 4);
    memcpy(world.data + 13, &y, 4);
    memcpy(world.data + 14, &z, 4);
    auxiliary.identity();
    refresh();
}

unsigned* IndexedColor::setPacked(unsigned* out, unsigned bgr)
{
    color = 0;
    color = closest((bgr >> 16) & 255, (bgr >> 8) & 255, bgr & 255);
    *out = color;
    return out;
}

unsigned* IndexedColor::setComponents(unsigned* out, int red, int green, int blue)
{
    color = 0;
    color = closest(red, green, blue);
    *out = color;
    return out;
}

extern "C" CameraMatrix identityMatrix;
CameraMatrix& CameraMatrix::loadIdentity()
{
    *this = identityMatrix;
    return *this;
}
