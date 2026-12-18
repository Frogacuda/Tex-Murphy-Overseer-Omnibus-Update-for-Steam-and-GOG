extern "C" void pausePanelAudio();
extern "C" void resumePanelAudio();
struct PanelTimer { void cancel(int,Window*); };
struct ItemHover { void move(int,int); };
struct PanelTransition {
    struct Operations {
        void* prefix[0x74/4];
        void (__thiscall* activate)(PanelTransition*,int);
        void* gap[(0xdc-0x78)/4];
        void (__thiscall* start)(PanelTransition*);
        void (__thiscall* show)(PanelTransition*,int);
        void (__thiscall* finish)(PanelTransition*);
        void* rest[(0xfc-0xe8)/4];
        void (__thiscall* refresh)(PanelTransition*);
    } *ops;
    char reserved[0x90-4];
    int phase;
    char gap[0xe4-0x94];
    int ticks;
    void prepare(int);
    void resume(int,int);
    void tick(unsigned);
    void options();
};
void PanelTransition::resume(int redraw,int mode)
{
    if (!phase || phase==5 || phase==6) return;
    prepare(0);
    windowManager->selectStripCursor(5);
    phase=4;
    ops->start(this);
    ops->show(this,mode);
    if (redraw) ops->refresh(this);
    ops->finish(this);
    phase=5;
}
void PanelTransition::tick(unsigned id)
{
    if (id!=0xa00 && id!=0xa01) return;
    if (--ticks>0) return;
    reinterpret_cast<PanelTimer*>(windowManager)->cancel(id,reinterpret_cast<Window*>(this));
    if (!ticks) {
        if (id==0xa00 && phase==3) reinterpret_cast<ModalWindow*>(this)->Resume(1,1);
        if (id==0xa01 && phase==7) reinterpret_cast<FoldingPane*>(this)->Suspend(1);
    }
    ticks=0;
}
void PanelTransition::options()
{
    if (sessionRunning) {
        pausePanelAudio();
        reinterpret_cast<FoldingPane*>(this)->Suspend(1);
        gameOptions();
        ops->activate(this,1);
        if (phase==6) {
            reinterpret_cast<ModalWindow*>(this)->Resume(1,1);
            auto* owner=reinterpret_cast<PanelTransition**>(windowManager)[1];
            owner->ops->activate(owner,1);
        }
        resumePanelAudio();
    }
    endPanelHelp(0);
}
void SliderPaint::click(int mx,int my)
{
    reinterpret_cast<PanelForwarder*>(this)->update();
    if (mode==3) reinterpret_cast<ModalWindow*>(this)->Resume(1,1);
    else if (count>0 && mx>x && mx<right && my>y && my<bottom) {
        pending=1;
        windowManager->capturePanel(reinterpret_cast<Window*>(this),1);
        dragY=my;
        dragOffset=offset;
    } else reinterpret_cast<ItemHover*>(itemPanel)->move(mx,my);
}

struct ToolbarHit {
    char prefix[0x2c];
    unsigned flags;
    char gap[0x98-0x30];
    int hit;
    char rest[0xf0-0x9c];
    Quad* areas[16];
    void show();
    int contains(int,int);
};
int ToolbarHit::contains(int x,int y)
{
    if (!(flags&8))
        for (auto* area:areas)
            if (area->contains(x,y)) return hit=1;
    return hit=0;
}

#pragma pack(push,1)
struct DialButtons {
    struct Graphic { void* frame; int image; };
    struct ButtonFrames {
        char prefix[0x8c];
        void* frame;
        void setup(int,unsigned char*,int,int,int,int);
    };
    char prefix[0x139];
    Graphic digits[10];
    char gap[0x4db-0x139-80];
    char code[9];
    int position;
    void initialize();
};
void DialButtons::initialize()
{
    unsigned char frames[]={0,1,2,3,255};
    reinterpret_cast<FocusPanel*>(this)->setup();
    for (int i=0;i<3;++i) {
        auto* button=reinterpret_cast<ButtonFrames*>(reinterpret_cast<DialogAction*>(this)->find(2200+i));
        const auto& digit=digits[code[position+i]-'0'];
        button->frame=digit.frame;
        button->setup(digit.image,frames,40,0,0,0);
    }
}
struct SoundButtons {
    struct Ops {
        void* prefix[0xa4/4];
        void (__thiscall* redraw)(SoundButtons*);
    } *ops;
    char prefix[16];
    int x,y;
    char gap[0x249-28];
    unsigned char flags;
    char reserved[0x4df-0x24a];
    int count;
    char pad[0x4fc-0x4e3];
    Quad* regions[1]; // trailing hit list
    void effect(int,int,int);
    void initialize();
    void click(unsigned,unsigned);
};
#pragma pack(pop)
void SoundButtons::initialize()
{
    reinterpret_cast<FocusPanel*>(this)->setup();
    for (int i=0;i<count;++i) {
        auto* child=reinterpret_cast<DialogAction*>(this)->find(2200+i);
        reinterpret_cast<unsigned*>(child)[0x2c/4]|=128;
    }
    if (!(flags&1)) {
        windowManager->pointer()->hideOnce(1);
        ops->redraw(this);
        effect(66,32,1);
        flags|=1;
        windowManager->pointer()->showOnce();
    }
}
void SoundButtons::click(unsigned mx,unsigned my)
{
    int frame=4;
    for (int i=0;i<count;++i) {
        if (!regions[i]->contains(mx-x,my-y)) continue;
        reinterpret_cast<ChoiceActions*>(this)->playSound(i,0);
        auto* child=reinterpret_cast<DialogAction*>(this)->find(2200+i);
        reinterpret_cast<PressFrames*>(child)->Animate(reinterpret_cast<char*>(&frame));
        break;
    }
}
