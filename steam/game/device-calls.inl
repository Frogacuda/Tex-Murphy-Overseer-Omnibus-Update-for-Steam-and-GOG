#include "device-calls.h"

void AAFont::release()
{
    if (loaded) {
        releaseStorage(data);
        data = nullptr;
    }
    releaseFontTables(0);
    loaded = 0;
}

void ClipHandle::release()
{
    if (active) close();
}

struct CanvasKeying {
    unsigned char reserved[0x5e];
    unsigned short flags;
    unsigned char gap[0xd4 - 0x60];
    unsigned key;
    int SetKeyed(int);
};

int CanvasKeying::SetKeyed(int enabled)
{
    const int previous = (flags >> 3) & 1;
    flags = (flags & ~8) | ((enabled & 1) << 3);
    reinterpret_cast<Canvas*>(this)->rasterMode((flags >> 4) & 15, -1);
    return previous;
}

void DialogAction::cancel()
{
    Window* control = find(2);
    reinterpret_cast<Window*>(this)->OnCommand(control, 100);
}

void RefreshPanel::refresh()
{
    paint();
    child->operations->refresh(child);
}

void HintPlacement::place()
{
    shape->move(left, top);
    setup();
    finishHint();
}

void RegionWindow::paint(RegionEvent* event)
{
    const Rect& area = event->region;
    destination->copy(area.left, area.top, source, area);
}

void TextWindow::openWithText(char* text, int x, int y, int w, int h,
                              Window* parent, int id, unsigned long style)
{
    open(x, y, w, h, parent, id, style);
    operations->setText(this, text, 0);
}

void OpcodeObjectSet::PlaceListener(const SceneVector* position, const SceneVector* front,
                                    const SceneVector* up)
{
    if (!active) return;
    using Position = int (__stdcall*)(Device*, SceneVector*);
    using Orientation = int (__stdcall*)(Device*, SceneVector*, SceneVector*);
    SceneVector location = *position;
    reinterpret_cast<Position>(device->controls[7])(device, &location);
    SceneVector forward = *front, vertical = *up;
    reinterpret_cast<Orientation>(device->controls[6])(device, &forward, &vertical);
}

struct SceneSlot {
    struct Interface {
        struct Operations {
            void* reserved[2];
            unsigned (__stdcall* release)(Interface*);
        } *operations;
    };
    struct Position {
        unsigned size, flags;
        float time;
        unsigned reserved[3];
    };
    struct Source {
        struct Methods {
            void* reserved[10];
            int (__stdcall* position)(Source*, Position*);
            void* gap[6];
            int (__stdcall* stop)(Source*);
        } *methods;
    };
    enum State : int { Ready, Playing, Paused, Closed };

    unsigned char prefix[0x34];
    int length, cursor, previous;
    unsigned char gap[12];
    float startTime;
    unsigned char buffers[0x40a4 - 0x50];
    State state;
    unsigned char tail[0x40c8 - 0x40a8];
    Source* owner;
    Interface* primary;
    Interface* secondary;
    void* context;
    void ReleaseDevices();
    void queueNormal(int);
    void queueStream(int);
};

void SceneSlot::ReleaseDevices()
{
    if (primary) primary->operations->release(primary);
    if (secondary) secondary->operations->release(secondary);
    context = nullptr;
    secondary = primary = nullptr;
    owner = nullptr;
}

void* StreamSetup::initialize(int a, int b)
{
    create(a, b);
    second = 0;
    first = 0;
    return this;
}
