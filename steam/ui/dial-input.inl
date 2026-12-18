void Window::pressToggle(int,int)
{
    if (!reinterpret_cast<int*>(this)[0x84/4]) return;
    auto* button=reinterpret_cast<OwnerControl*>(this);
    if (reinterpret_cast<unsigned char*>(this)[0xa0]&1) {
        button->draw(button->state ? 2 : 4);
        parent->OnCommand(this,100);
    } else if (!button->state) {
        CaptureFocus(0);
        button->draw(4);
    }
}

extern "C" int secondaryText;
struct PromptLines {
    char prefix[0x109];
    char primary[128],secondary[128];
    void initialize();
};
void PromptLines::initialize()
{
    auto* dialog=reinterpret_cast<DialogAction*>(this);
    auto* first=reinterpret_cast<TextWindow*>(dialog->find(0x817));
    first->operations->setText(first,primary,0);
    reinterpret_cast<int*>(first)[0x84/4]=0;
    auto* second=reinterpret_cast<TextWindow*>(dialog->find(0x81a));
    if (secondaryText) second->operations->setText(second,secondary,0);
    else {
        auto* child=reinterpret_cast<SavedBackdrop*>(second);
        child->ops->close(child,1);
    }
}

#pragma pack(push,1)
struct DialSelection {
    struct Ops {
        void* prefix[0xa4/4];
        void (__thiscall* paint)(DialSelection*);
        void* gap[(0xec-0xa8)/4];
        void (__thiscall* update)(DialSelection*);
    } *ops;
    char gap[0x249-4];
    unsigned char flags;
    char reserved[0x4e9-0x24a];
    int index;
    void draw(int);
    void forward(int);
    void finish(int);
    void initialize();
    void show();
    void key(int);
    void select(int,int);
    __forceinline Window* button(int i) {
        return reinterpret_cast<DialogAction*>(this)->find(2200+i);
    }
    __forceinline void refresh() {
        draw(1);
        reinterpret_cast<ToggleBoard*>(this)->refresh(1);
    }
};
#pragma pack(pop)
void DialSelection::initialize()
{
    reinterpret_cast<FocusPanel*>(this)->setup();
    for (int i=0;i<5;++i) {
        auto* child=button(i);
        reinterpret_cast<FocusPanel*>(child)->ownerDraw();
        reinterpret_cast<unsigned*>(child)[0x2c/4]&=~128u;
    }
    draw(0);
    if (!scriptBytes[0]) windowManager->SetTimer(reinterpret_cast<Window*>(this),0,400);
    else {
        ops->paint(this);
        finish(0);
    }
}
void DialSelection::show()
{
    reinterpret_cast<Dialog*>(this)->DoModal();
    reinterpret_cast<PuzzleDialog*>(this)->awardSmall();
    if (awardFlags.contains(4)) awardFlags.set(5);
    ops->update(this);
    if (!(scriptBytes[0]&1)) return;
    windowManager->pointer()->hideOnce(1);
    draw(1);
    if (flags&2) scheduleScriptEvent(2000,0);
    else {
        reinterpret_cast<SoundButtons*>(this)->effect(96,13,1);
        flags|=2;
    }
    windowManager->pointer()->showOnce();
}
void DialSelection::key(int code)
{
    forward(code);
    if (code==0x25) {
        if (--index<0) index=4;
    } else if (code==0x27) {
        if (++index>4) index=0;
    } else return;
    button(index)->SetFocus();
    refresh();
}
void DialSelection::select(int x,int y)
{
    for (int i=0;i<5;++i) {
        auto* bounds=reinterpret_cast<Rect*>(reinterpret_cast<char*>(button(i))+0x14);
        if (x<bounds->left || x>bounds->right || y<bounds->top || y>bounds->bottom) continue;
        if (index==i) break;
        index=i;
        refresh();
    }
}

#pragma pack(push,1)
struct MeterScore {
    char prefix[0x1e9];
    int remaining,completed,qualifying;
    char gap[0x333-0x1f5];
    ActorPose* current;
    void notify();
    void complete(ActorPose*);
};
#pragma pack(pop)
void MeterScore::complete(ActorPose* actor)
{
    if (actor->pose!=2) return;
    auto* actions=reinterpret_cast<PoseActions*>(this);
    actions->drawSprite(unsigned(actor));
    actions->setPose(unsigned(actor),3);
    if (actor->variant==1) {
        --remaining;
        ++completed;
        if (current->reserved[0]<=440 || ++qualifying<5 || current->pose==2 || current->pose==3) return;
        scriptBytes[0]=1;
    } else scriptBytes[0]=5;
    notify();
}
