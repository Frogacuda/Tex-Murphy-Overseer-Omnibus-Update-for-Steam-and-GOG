CursorImage* TGAImage::GetCanvas(int mode, int option)
{
    if (!ownsImage) {
        if (format==1) buildPixels(mode,option);
        else if (format==2) buildLabel(mode,option);
    }
    auto* result=image;
    if (mode==2) {
        image=nullptr;
        ownsImage=0;
    }
    return result;
}

extern "C" {
    void gameOptions();
    extern int searchSteps, productReady;
    extern unsigned char rasterProduct[256][256];
    void initializeProduct()
    {
        if (productReady) return;
        for (int row=0; row<256; ++row)
            for (int col=0; col<256; ++col)
                rasterProduct[row][col]=static_cast<unsigned char>((row*col)>>8);
        productReady=1;
    }
}

#pragma pack(push,1)
struct RouteBoard {
    struct Tile { unsigned char distance; unsigned short flags; };
    char prefix[0x120b];
    Tile tiles[256];
    Rect bounds;
    Tile* horizontal[100];
    Tile* vertical[100];
    Tile* path[100];
    Tile* goals[4];
    Tile** next;
    Tile** shortest;
    struct Direction { unsigned short mask; int delta; } directions[4];
    int* best;
    int widthSteps,heightSteps,depth;
    int reserved,blocked,unused,solved;

    void draw(int,Tile**,int);
    void paintPaths(int);
    int solve();
    void connect(AnchoredArea*,int);
    void visit(Tile*);
    void start(int,int);
};
#pragma pack(pop)
void RouteBoard::start(int x,int y)
{
    for (auto& tile:tiles) {
        tile.flags &= ~32;
        tile.distance=255;
    }
    depth=searchSteps=0;
    next=path;
    visit(&tiles[16*y+x]);
}

struct PuzzleActions : Dialog {
    void key(int);
    void command(Window*, int);
    void accept();
    void previous();
    void next();
    void paintPanel();
    void paintControls();
    void startBoard();
    void message();
};
void PuzzleActions::key(int key)
{
    if (key!=0x70 && key!=0x73) {
        reinterpret_cast<KeyDialog*>(this)->defaultKey(key);
        return;
    }
    windowManager->PauseTimers(nullptr,-1);
    if (key==0x70) gameHelp->show(this,743);
    else gameOptions();
    windowManager->UnpauseTimers(nullptr,-1);
}
void PuzzleActions::command(Window* control, int event)
{
    int id=*reinterpret_cast<int*>(reinterpret_cast<char*>(control)+0x24);
    if (id==1 || id==2) {
        if (event==100) { accept(); EndDialog(0); }
    } else if (id==0x899) previous();
    else if (id==0x89a) next();
}
void PuzzleActions::startBoard()
{
    reinterpret_cast<BoardScale*>(this)->initializeBoard();
    auto* bytes=reinterpret_cast<unsigned char*>(this);
    bytes[0x825]|=0x40;
    if (!(bytes[0x11fd]&1)) {
        Show();
        windowManager->pointer()->hideOnce(1);
        reinterpret_cast<PuzzleDialog*>(this)->speech(96,7,1);
        windowManager->pointer()->showOnce();
        bytes[0x11fd]|=1;
    }
}
void PuzzleActions::message()
{
    Dialog::DoModal();
    if (scriptBytes[0]!=1) return;
    unsigned char ink[]={0,0,255};
    windowManager->pointer()->hideOnce(1);
    auto label=reinterpret_cast<SceneHighlight*>(this);
    label->drawLabel(label->window,33,label->font,ink,0);
    scheduleScriptEvent(2000,0);
    windowManager->pointer()->showOnce();
}
void PuzzleActions::paintPanel()
{
    auto* screen=windowManager->Screen();
    auto* bytes=reinterpret_cast<unsigned char*>(screen);
    auto& mode=*reinterpret_cast<unsigned short*>(bytes+0x5e);
    mode|=8;
    screen->rasterMode((mode>>4)&15,-1);
    unsigned key;
    *reinterpret_cast<unsigned*>(bytes+0xd4)=*screen->operations->color(screen,&key,252,0,252);
    Dialog::Paint();
    paintControls();
}

#pragma pack(push,1)
struct MeterGame : Dialog {
    // The mini-game stores its background behind the dialog header.
    void score(int);
    void level(int);
    void apply(ActorPose*);
    int start();
    void key(int);
    int click(int,int);
    void toggle(int,int);
    __forceinline ActorPose* selected() {
        return *reinterpret_cast<ActorPose**>(reinterpret_cast<char*>(this)+0x333);
    }
    __forceinline unsigned char& waiting() { return reinterpret_cast<unsigned char*>(this)[0x1fa]; }
    __forceinline bool locked() { return reinterpret_cast<unsigned char*>(this)[0x1f9]!=0; }
};
#pragma pack(pop)
int MeterGame::start()
{
    objectService->reset();
    windowManager->kill(this,0);
    auto** layers=reinterpret_cast<Canvas**>(reinterpret_cast<char*>(this)+0x101);
    layers[1]->blit(0,0,layers[0]);
    waiting()=0;
    score(1);
    level(1);
    Paint();
    windowManager->pointer()->showOnce();
    return windowManager->SetTimer(this,1,50);
}
void MeterGame::key(int key)
{
    if (key==27) EndDialog(0);
    else if (waiting()) start();
    else if (!locked()) reinterpret_cast<ChoiceSequence*>(this)->enter(key);
}
int MeterGame::click(int x,int y)
{
    if (waiting()) return start();
    windowManager->capturePanel(nullptr,0);
    Window* hit=windowManager->InWindow(this,x,y);
    if (hit && hit!=this) hit->OnLBDown(x,y);
    if (!locked() && hit==this) apply(selected());
    windowManager->capturePanel(this,1);
    return SetFocus();
}
void MeterGame::toggle(int,int)
{
    if (waiting()) { start(); return; }
    auto* actions=reinterpret_cast<PoseActions*>(this);
    auto* actor=selected();
    if (actor->pose==0) actions->activate(unsigned(actor));
    else if (actor->pose==1) actions->deactivate(unsigned(actor));
}

static_assert(sizeof(RouteBoard)==0x1a1b);
extern "C" {
    extern unsigned short wallMasks[16];
    extern unsigned char wallEdges[10][3];
}
void RouteBoard::connect(AnchoredArea* tile,int type)
{
    int x=tile->bounds.left, y=tile->bounds.top;
    if (x<bounds.left || x>bounds.right || y<bounds.top || y>bounds.bottom) return;
    x=(x-bounds.left)/21;
    y=(y-bounds.top)/21;
    if (type>3) type=3;
    auto mask=wallMasks[type*4+(tile->snapBlocked>>1)];
    auto* edge=wallEdges;
    for (;mask;mask>>=1,++edge) {
        if (!(mask&1)) continue;
        int col=x+(*edge)[0],row=y+(*edge)[1];
        if (col>=16 || row>=16) continue;
        int index=row*16+col;
        if (!(*edge)[2]) {
            if (col>=15) continue;
            tiles[index].flags|=0x800;
            tiles[index+1].flags|=0x400;
        } else {
            if (row>=15) continue;
            tiles[index].flags|=0x200;
            tiles[index+16].flags|=0x100;
        }
    }
}

void RouteBoard::visit(Tile* tile)
{
    if (depth+1>=*best) return;
    if ((tile->flags&32) && static_cast<signed char>(tile->distance)<=depth) return;
    *next++=tile;
    tile->distance=static_cast<unsigned char>(depth++);
    tile->flags|=32;
    ++searchSteps;
    if (tile->flags&16) reinterpret_cast<BoardPath*>(this)->consider(unsigned(tile));
    for (auto& direction:directions)
        if (tile->flags&direction.mask) visit(tile+direction.delta);
    --next;
    --depth;
}

int RouteBoard::solve()
{
    if (blocked) return 0;
    solved=0;
    best=&widthSteps;
    shortest=horizontal;
    for (int i=0;i<4;++i) goals[i]=tiles+16*(i+1)*3+15;
    directions[0]={0x808,1};
    directions[1]={0x101,-16};
    directions[2]={0x202,16};
    directions[3]={0x404,-1};
    *best=100;
    for (int y=3;y<=12 && *best!=15;y+=3) start(0,y);
    if (widthSteps!=100) ++solved;

    best=&heightSteps;
    shortest=vertical;
    for (int i=0;i<4;++i) goals[i]=tiles+240+(i+1)*3;
    directions[0]={0x202,16};
    directions[1]={0x404,-1};
    directions[2]={0x808,1};
    directions[3]={0x101,-16};
    *best=100;
    for (int x=3;x<=12 && *best!=15;x+=3) start(x,0);
    if (heightSteps!=100) ++solved;
    return solved==2;
}

void RouteBoard::paintPaths(int target)
{
    if (widthSteps!=100) draw(target,horizontal,widthSteps);
    if (heightSteps!=100) draw(target,vertical,heightSteps);
}
