struct ScaleStep { short y; unsigned char scale,unused; };
extern "C" ScaleStep panelScales[8];
#pragma pack(push,1)
struct BoardSelection {
    char prefix[0x1357];
    unsigned char states[144];
    int selected;
    void clear();
    void mark(int,int);
    void play(int,int,int);
    void select(int);
    void draw(AnchoredArea*,Canvas*,int);
    void scale(AnchoredArea*,Canvas*,int);
};
void BoardSelection::select(int index)
{
    if (selected>=0) {
        bool same=selected==index;
        clear();
        if (same) return;
    }
    selected=index;
    states[index]=2;
    mark(index,1);
    play(0,0,index);
}
void BoardSelection::scale(AnchoredArea* tile,Canvas* screen,int mode)
{
    if (tile->id>22) {
        int x,y;
        reinterpret_cast<AreaLayout*>(this)->anchor(tile,&x,&y);
        for (unsigned i=0;i<8;++i) {
            const auto& step=panelScales[i];
            if (step.y<=y) { tile->scale=step.scale; break; }
        }
    }
    draw(tile,screen,mode);
}

struct ScorePage {
    struct Child {
        struct Ops {
            void* prefix[0xd0/4];
            void (__thiscall* reset)(Child*);
            void (__thiscall* disable)(Child*);
        } *ops;
    };
    char prefix[0x209];
    int position,selection,scroll,limit,page;
    void clear(int);
    void paint();
    void show(int);
    void initialize();
};
void ScorePage::initialize()
{
    auto* dialog=reinterpret_cast<DialogAction*>(this);
    auto* first=reinterpret_cast<Child*>(dialog->find(0x82d));
    first->ops->reset(first);
    for (int id=0x899;id<=0x8a4;++id) {
        auto* child=reinterpret_cast<Child*>(dialog->find(id));
        child->ops->disable(child);
    }
    clear(1);
    selection=-1;
    scroll=position=0;
    paint();
    reinterpret_cast<ScoreHistory*>(this)->push(0);
    limit=25;
    page=0;
    show(0);
}

struct MarkerDisplay {
    struct Ops {
        void* prefix[0xa4/4];
        void (__thiscall* refresh)(MarkerDisplay*);
        void* gap[(0xf8-0xa8)/4];
        int (__thiscall* solved)(MarkerDisplay*);
    } *ops;
    char prefix[0x101-4];
    PaintTarget* target;
    char gap[0x119-0x105];
    int count;
    char pad[0x13c-0x11d];
    struct Mark { short x,y; } marks[20];
    char rest[0x120b-0x13c-sizeof(marks)];
    Canvas* marker;
    Rect source;
    void display();
};
void MarkerDisplay::display()
{
    reinterpret_cast<BoardScale*>(this)->initializeBoard();
    for (int i=0;i<count;++i) target->copy(marks[i].x-15,marks[i].y,marker,source);
    windowManager->pointer()->hideOnce(1);
    ops->refresh(this);
    if (ops->solved(this)) reinterpret_cast<Dialog*>(this)->EndDialog(0);
    windowManager->pointer()->showOnce();
}

struct StripPanel {
    char prefix[0x90];
    int mode,offsetActive;
    struct Shelf {
        char prefix[0x2fe];
        int start,capacity;
        void compact(int);
    };
    void layout(PaintTarget*);
    void close();
    void reset();
};
void StripPanel::close()
{
    auto* shelf=reinterpret_cast<Shelf*>(inventoryRefresh);
    shelf->compact(mode==5 || mode==6 ? shelf->capacity : shelf->start);
    layout(nullptr);
    auto* strip=reinterpret_cast<StripDrag*>(this);
    strip->dragging=0;
    strip->draw();
    releaseStripResources();
}
void StripPanel::reset()
{
    finishHint();
    auto* shelf=reinterpret_cast<Shelf*>(inventoryRefresh);
    shelf->compact(offsetActive ? shelf->start : 0);
    if (mode==9) {
        layout(panelPainter()->start(nullptr));
        panelPainter()->finish();
    }
}

struct PreviewPanel {
    char prefix[0x18d];
    Canvas* image;
    char gap[0x25e-0x191];
    int detail,hidden,selection;
    char pad[8];
    int x,y;
    void prepare();
    void paintDetails();
    void paint();
};
void PreviewPanel::paint()
{
    prepare();
    if (detail) { paintDetails(); return; }
    if (hidden) return;
    panelScreen(nullptr)->blit(x,y,image);
    panelPainter()->finish();
    if (selection>=0) {
        auto* child=reinterpret_cast<RefreshPanel::Child**>(screenService)[0xc4/4];
        child->operations->refresh(child);
    }
}

struct ChoiceCheck {
    char prefix[0x113];
    struct Row { char gap[8]; unsigned char state; char tail[2]; } rows[20];
    char gap[4];
    int count;
    int check();
};
#pragma pack(pop)
struct QuestionBox { int ask(char*,char*,unsigned); };
extern "C" char progressTitle[];
int ChoiceCheck::check()
{
    for (int i=0;i<count;++i) {
        if (rows[i].state<=1) continue;
        char title[50],body[256];
        gameResources->GetString(48,title,sizeof(title));
        gameResources->GetString(49,body,sizeof(body));
        reinterpret_cast<QuestionBox*>(windowManager->Root())->ask(body,title,2);
        reinterpret_cast<Window*>(this)->SetFocus();
        return 1;
    }
    return 0;
}
void PuzzleProgress::confirm()
{
    Count();
    if (marked==exact) return;
    char body[80];
    gameResources->GetString(63,body,sizeof(body));
    if (reinterpret_cast<QuestionBox*>(windowManager->Root())->ask(body,progressTitle,4)!=6) return;
    for (int i=0;i<25;++i)
        if (puzzleFlags[i]&4) {
            puzzleFlags[i]=2;
            itemStateChanged=1;
        }
}

void SmallSlotList::release()
{
    gameResources->FreeFont(font);
    for (auto& slot:entries) if (slot.id!=-1) clear(&slot);
    reinterpret_cast<unsigned*>(surface)[0x94/4]=savedCanvasState;
    surface->operations->destroy(surface,1);
    releaseStorage(secondBuffer);
    releaseStorage(firstBuffer);
}

#pragma pack(push,1)
struct CodeAnswer {
    char prefix[0x111];
    unsigned char expected[0x4db-0x111];
    int length;
    unsigned char input[0x50c-0x4df];
    int mode;
    int matches();
};
#pragma pack(pop)
int CodeAnswer::matches()
{
    if (mode==0) {
        for (int i=0;;++i) {
            if (input[i]!=expected[i]) return 0;
            if (!input[i]) return 1;
        }
    }
    // The alternate rule checks membership without consuming matches.
    if (mode!=1 || length!=3) return 0;
    for (int i=0;i<3;++i)
        if (!findByte(input,expected[i],3)) return 0;
    return 1;
}

struct ScriptQuestion {
    char prefix[0x10];
    unsigned char *start,*cursor;
    void branch();
};
void ScriptQuestion::branch()
{
    reinterpret_cast<SceneHover*>(screenService)->release(1);
    reinterpret_cast<RoomOverlay**>(screenService)[0xbc/4]->update();
    char body[100],title[50];
    gameResources->GetString(10,body,sizeof(body));
    gameResources->GetString(9,title,sizeof(title));
    if (reinterpret_cast<QuestionBox*>(windowManager->Root())->ask(body,title,4)==6)
        cursor=start+(cursor[0] | (cursor[1]<<8));
    else cursor+=2;
}
