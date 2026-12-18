struct SceneBlock { int prefix[6],busy; };
struct HoverQuery { int hit(int,int); };
struct HoverScript {
    unsigned char prefix[2],query,pad[2],result[2];
    int run(int);
};
struct HoverCursor { void set(void*); };
extern "C" {
    extern SceneBlock* sceneBlock;
    extern int sceneBusy;
    void activateHit(void*,int,int,int,int);
}
struct SceneLayer {
    struct Ops {
        void* prefix[0x74/4];
        void (__thiscall* activate)(SceneLayer*,int);
        void* unused;
        void (__thiscall* refresh)(SceneLayer*);
    } *ops;
    char gap[0x3c-4];
    SceneLayer* next;
    char rest[0x108-0x40];
    int busy;
};
struct SceneHover {
    struct Ops {
        void* prefix[0xac/4];
        int (__thiscall* focus)(SceneHover*);
    } *ops;
    char gap[0x34-4];
    SceneLayer* first;
    char pad[0x88-0x38];
    int x,y,reserved[2],dragging,unused;
    void* cursor;
    int current,mode,rest[2];
    SceneLayer* panels[4];
    void enter();
    void release(int);
    void move(int,int,int);
    void click(int,int);
};
void SceneHover::enter()
{
    windowManager->pointer()->select(5);
    if (!sessionRunning) {
        mode=1;
        panels[0]->ops->activate(panels[0],1);
    } else if (forceDisplay) mode=0;
    for (auto* layer=first;layer;layer=layer->next)
        layer->ops->refresh(layer);
}
void SceneHover::release(int enable)
{
    if (!dragging) return;
    sceneActions->refresh();
    dragging=0;
    windowManager->pointer()->select(5);
    windowManager->pointer()->place(x,y);
    windowManager->pointer()->showOnce();
    if (enable) {
        reinterpret_cast<ListBox*>(panels[2])->enableList();
        reinterpret_cast<ListBox*>(panels[0])->enableList();
        reinterpret_cast<ListBox*>(panels[1])->enableList();
        reinterpret_cast<ListBox*>(panels[3])->enableList();
    }
}
void SceneHover::move(int mx,int my,int force)
{
    int hit=reinterpret_cast<HoverQuery*>(roomEntry)->hit(mx,my);
    if (current==hit && !force) return;
    current=hit;
    if (hit>=0) {
        auto* script=reinterpret_cast<HoverScript*>(scriptOptions);
        script->query=1;
        int valid=script->run(hit);
        script->query=0;
        if (valid && (script->result[0] || script->result[1])) {
            reinterpret_cast<HoverCursor*>(windowManager)->set(cursor);
            return;
        }
    }
    windowManager->selectStripCursor(5);
}
void SceneHover::click(int mx,int my)
{
    if (panels[3]->busy || dragging || sceneBusy || sceneBlock->busy || forceDisplay) return;
    reinterpret_cast<FoldingPane*>(panels[3])->Suspend(1);
    reinterpret_cast<FoldingPane*>(panels[1])->Suspend(1);
    int hit=reinterpret_cast<HoverQuery*>(roomEntry)->hit(mx,my);
    if (hit<0) return;
    activateHit(this,hit,mx,my,1);
    current=0xabcd;
    ops->focus(this);
}
