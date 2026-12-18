#pragma pack(push,1)
struct SavedBackdrop {
    struct Ops {
        void* prefix[0xa8/4];
        void (__thiscall* close)(SavedBackdrop*,int);
    } *ops;
    int state;
    char reserved[8];
    Canvas* image;
    char gap[0x21e-20];
    Canvas* saved;
    void reset();
    void close(int);
};
void SavedBackdrop::close(int keep)
{
    if (!keep) state=0;
    reset();
    ops->close(this,1);
    if (image) {
        image->operations->destroy(image,1);
        image=nullptr;
    }
    if (saved) {
        saved->operations->destroy(saved,1);
        saved=nullptr;
    }
}
struct BoardCrop {
    char prefix[0x105];
    Canvas* image;
    Canvas* patch;
    void resize(int,int);
    void capture(Rect);
    void restore(Rect);
};
#pragma pack(pop)
void BoardCrop::capture(Rect r)
{
    int w=span(r.left,r.right),h=span(r.top,r.bottom);
    auto* surface=reinterpret_cast<RasterSurface*>(patch);
    if (surface->width!=w || surface->height!=h)
        reinterpret_cast<BoardCrop*>(patch)->resize(w,h);
    reinterpret_cast<PaintTarget*>(patch)->copy(0,0,image,r);
}
void BoardCrop::restore(Rect r)
{
    Rect source;
    int w=IntegerMagnitude(int(unsigned(r.right)-r.left));
    int h=IntegerMagnitude(int(unsigned(r.bottom)-r.top));
    if (w>0) source.right=w; else source.left=w;
    if (h>0) source.bottom=h; else source.top=h;
    reinterpret_cast<PaintTarget*>(image)->copy(r.left,r.top,patch,source);
}

void SceneItems::render()
{
    marker(x,y,1);
    for (int i=14;i>=0;--i)
        if (actors[i].flags&1) draw(&actors[i],1);
    change(3);
    for (auto& actor:actors)
        if (actor.flags&1) draw(&actor,2);
    marker(x,y,2);
    ops->refresh(this);
}
void SceneItems::step()
{
    for (auto& actor:actors) {
        if (!(actor.flags&1)) continue;
        if (actor.flags&2) {
            locate(actor.x,actor.y,&actor.level,&actor.mode);
            actor.flags&=~2;
            continue;
        }
        if (actor.flags&8) follow(&actor);
        else advance(&actor);
        if (level>=0) visitActor(&actor);
        actor.moving=0;
    }
}
