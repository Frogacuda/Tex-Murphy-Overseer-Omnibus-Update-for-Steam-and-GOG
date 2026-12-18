extern "C" {
    extern unsigned char useWallClock, wallInterval;
    extern unsigned short wallFraction;
}

#pragma pack(push, 1)
struct TimerView {
    char prefix[0x10b4];
    unsigned* saved;
    char gap[0x1a23-0x10b8];
    unsigned elapsed;
    ProgressBadge* badge;
    void Refresh();
};
struct TileLimits {
    char prefix[0x10d];
    unsigned x, y;
    char gap[0x10b8-0x115];
    Rect limits;
    void clip(AnchoredArea*);
};
struct TileDrop {
    char prefix[0x544];
    AnchoredArea* tile;
    char gap[0x121f-0x548];
    unsigned char moved;
    void play(int,int);
    void drop(int,int);
};
struct PuzzleClips {
    char prefix[0x11f5];
    unsigned playing;
    int index;
    unsigned char flags, deferred;
    int clipState(int);
    void tick(int);
};
struct PictureStream {
    struct Player { virtual void dispose(int); };
    unsigned char active;
    char prefix[0x1e];
    void* buffer;
    Player* player;
    char gap[8];
    int stream;
    unsigned char ready;
    void close();
};
struct FoldingPane { void Suspend(int); };
struct ChoiceEntries {
    char prefix[0x134];
    int count;
    char gap[12];
    void* text[128];
    int values[128];
    void clear(int);
};
#pragma pack(pop)

void TimerView::Refresh()
{
    reinterpret_cast<LargeStatusPanel*>(this)->restore();
    elapsed = *saved;
    int left;
    if (useWallClock)
        left = wallInterval < 10 ? (9-wallInterval)*30 + wallFraction/10 : 1;
    else
        left = int((scoreMode ? 120u : 300u) - elapsed);
    badge->remaining = left < 1 ? 1 : left;
}

void TileLimits::clip(AnchoredArea* tile)
{
    const Rect& b = tile->bounds;
    windowManager->pointer()->ClipTo(int(x+limits.left-b.left), int(y+limits.top-b.top),
        int(x+limits.right-b.right), int(y+limits.bottom-b.bottom));
}

void PuzzleDialog::releaseTile(int x, int y)
{
    if (reinterpret_cast<DragState*>(this)->dragging) {
        endDrag(x,y);
        return;
    }
    windowManager->capturePanel(nullptr,0);
    Window* hit = windowManager->InWindow(this,x,y);
    if (hit && hit != this) hit->OnLBUp(x,y);
    windowManager->capturePanel(this,1);
    SetFocus();
}

void TileDrop::drop(int x, int y)
{
    auto* selected = tile;
    reinterpret_cast<PuzzleDialog*>(this)->releaseTile(x,y);
    if (!selected || !moved || !reinterpret_cast<MarkerBoard*>(this)->State()) return;
    int ax, ay;
    reinterpret_cast<AreaLayout*>(this)->anchor(selected,&ax,&ay);
    if (selected->x == ax && selected->y == ay) play(0,0);
}

void PuzzleClips::tick(int timer)
{
    if (timer == 231) windowManager->kill(reinterpret_cast<Window*>(this),timer);
    if (timer != 101 || !playing) return;
    int status = reinterpret_cast<PuzzleClips*>(objectService)->clipState(index);
    if (status == 0 || status == 3) {
        playing = 0;
        flags |= deferred;
        deferred = 0;
    }
}

void PictureStream::close()
{
    if (buffer) freeGameObject(buffer);
    if (player) player->dispose(1);
    if (stream) packReader->closeStream(stream);
    stream = 0;
    active = 0;
    player = nullptr;
    buffer = nullptr;
    ready = 0;
}

void ChoiceEntries::clear(int mode)
{
    reinterpret_cast<FoldingPane*>(this)->Suspend(mode);
    reinterpret_cast<Window*>(this)->Disable();
    for (int i=0; i<count; ++i) {
        if (text[i]) freeGameObject(text[i]);
        text[i] = nullptr;
        values[i] = -1;
    }
}
