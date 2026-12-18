static __forceinline PaintManager* panelPainter() { return reinterpret_cast<PaintManager*>(windowManager); }
static __forceinline Canvas* panelScreen(void* owner)
{
    return reinterpret_cast<Canvas*>(panelPainter()->start(static_cast<Window*>(owner)));
}
static __forceinline void setPanelKey(Canvas* surface)
{
    unsigned key;
    auto* bytes=reinterpret_cast<unsigned char*>(surface);
    *reinterpret_cast<unsigned*>(bytes+0xd4)=*surface->operations->color(surface,&key,252,0,252);
}
static __forceinline void enablePanelKey(Canvas* surface)
{
    auto& mode=*reinterpret_cast<unsigned short*>(reinterpret_cast<char*>(surface)+0x5e);
    mode|=8;
    surface->rasterMode((mode>>4)&15,-1);
}

#pragma pack(push,1)
struct PuzzleLayer {
    char prefix[20];
    int x,y;
    char reserved[0x105-28];
    Canvas* picture;
    SettingsTabs* tabs;
    Canvas* overlay;
    char gap[0x131-0x111];
    int state;
    void refresh();
    void paint();
    void paintOverlay();
};
void PuzzleLayer::paint()
{
    auto* screen=panelScreen(nullptr);
    enablePanelKey(screen);
    setPanelKey(screen);
    screen->blit(x,y,picture);
    state=0;
    refresh();
    panelPainter()->finish();
}
void PuzzleLayer::paintOverlay()
{
    auto* screen=panelScreen(nullptr);
    reinterpret_cast<Dialog*>(this)->Dialog::Paint();
    setPanelKey(screen);
    enablePanelKey(screen);
    screen->blit(x+444,y+199,overlay);
    tabs->draw();
    panelPainter()->finish();
}

struct PanelImage {
    char prefix[20];
    int x,y;
    char gap[0x84-28];
    Canvas* source;
    Canvas* target;
    int unused,mode,dirty;
    char pad[0xe8-0x98];
    Canvas* copy;
    char rest[0x13c-0xec];
    int position;
    void select(int);
    void reset();
    void paint();
};
void PanelImage::reset()
{
    if (!copy) {
        auto* size=reinterpret_cast<int*>(source)+2;
        copy=source->operations->create(source,size[0],size[1]);
    }
    copy->blit(0,0,source);
    target=copy;
    position=0;
    select(1);
}
void PanelImage::paint()
{
    if (mode==5 || mode==6) {
        auto* screen=panelScreen(this);
        enableDrawingKey(screen);
        screen->blit(x,y,copy);
        panelPainter()->finish();
    }
}

extern "C" {
    extern int thumbX,thumbY,thumbRange,knobX,knobY;
}
struct SliderFocus { void release(Window*); };
struct SliderPaint {
    char prefix[0x88];
    Canvas* target;
    int unused,mode,dirty;
    char gap[0x110-0x98];
    Canvas* image;
    int count,index,offset;
    int dragY,dragOffset;
    char pad[0x134-0x128];
    int x,y,right,bottom,pending;
    void click(int,int);
    void restore(Canvas*);
    void draw(Canvas*);
    void release(int,int);
};
void SliderPaint::draw(Canvas* screen)
{
    if (mode==5 || mode==6 || (dirty && screen)) {
        enableDrawingKey(screen);
        screen->blit(x,y,image);
    }
    enableDrawingKey(target);
    target->blit(thumbX,thumbY+offset,image);
}
void SliderPaint::release(int,int)
{
    reinterpret_cast<PanelForwarder*>(this)->update();
    if (!pending) return;
    reinterpret_cast<SliderFocus*>(windowManager)->release(nullptr);
    auto* screen=panelScreen(this);
    restore(screen);
    offset=count==1 ? 0 : index*thumbRange/(count-1);
    reinterpret_cast<HoverActions*>(this)->setup();
    draw(screen);
    panelPainter()->finish();
    pending=0;
}
struct KnobPaint {
    char prefix[0x88];
    Canvas* target;
    int unused,mode,dirty;
    char gap[0xf8-0x98];
    Canvas* image;
    int unused2[2],offset;
    char pad[0x11c-0x108];
    int x,y;
    void draw(Canvas*);
};
void KnobPaint::draw(Canvas* screen)
{
    if (screen && (mode==5 || mode==6 || dirty)) {
        enableDrawingKey(screen);
        screen->blit(x,y,image);
    }
    enableDrawingKey(target);
    target->blit(knobX,knobY+offset,image);
}
struct BackdropPanel {
    RefreshPanel::Child child;
    char gap[0x2c-4];
    unsigned flags;
    char pad[0x21e-0x30];
    Canvas* background;
    char rest[0x2a2-0x222];
    int pending;
    void update(int);
};
void BackdropPanel::update(int)
{
    auto* panel=reinterpret_cast<Entry*>(this);
    if (panel->visible() && !(flags&2)) child.operations->refresh(&child);
    else if (!panel->visible() && (flags&2) && reinterpret_cast<unsigned char*>(scriptOptions)[0x21] && background && pending) {
        panelScreen(nullptr)->blit(0,0,background);
        panelPainter()->finish();
        pending=0;
    }
}
#pragma pack(pop)
