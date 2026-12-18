struct BorderPen {
    void plot(unsigned*,int,int);
    void mark(unsigned*);
};
extern "C" unsigned focusInk;
struct ControlBorder {
    char prefix[0x50];
    ControlColor colors;
    static __forceinline unsigned rgb(ControlColor::Color c) {
        return c.blue | (c.green<<8) | (c.red<<16);
    }
    __forceinline void bevel(Canvas* c,Rect r,int first,int last);
    void lower(Canvas*,Rect);
    void raise(Canvas*,Rect);
    void focus(Canvas*,Rect);
};
__forceinline void ControlBorder::bevel(Canvas* c,Rect r,int first,int last)
{
    unsigned ink;
    auto* pen=reinterpret_cast<BorderPen*>(c);
    c->operations->packedColor(c,&ink,rgb(colors.slots[first]));
    c->penX=r.right;
    c->penY=r.top;
    c->lineTo(r.left,r.top);
    c->lineTo(r.left,r.bottom);
    c->operations->packedColor(c,&ink,rgb(colors.slots[0]));
    pen->mark(&ink);
    c->penX=r.left+1;
    c->penY=r.bottom;
    c->operations->packedColor(c,&ink,rgb(colors.slots[last]));
    c->lineTo(r.right,r.bottom);
    c->lineTo(r.right,r.top);
    c->operations->packedColor(c,&ink,rgb(colors.slots[0]));
    pen->mark(&ink);
}
void ControlBorder::lower(Canvas* c,Rect r) { bevel(c,r,2,1); }
void ControlBorder::raise(Canvas* c,Rect r) { bevel(c,r,1,2); }
void ControlBorder::focus(Canvas* c,Rect r)
{
    int mode=c->rasterMode(1,-1);
    reinterpret_cast<unsigned*>(c)[0x90/4]=focusInk;
    auto* pen=reinterpret_cast<BorderPen*>(c);
    unsigned ink;
    for (int x=r.left;x<r.right;x+=2) {
        pen->plot(&ink,x,r.top);
        pen->plot(&ink,x,r.bottom);
    }
    for (int y=r.top;y<r.bottom;y+=2) {
        pen->plot(&ink,r.left,y);
        pen->plot(&ink,r.right,y);
    }
    c->rasterMode(mode,-1);
}

void Window::Center()
{
    Rect root=windowManager->Root()->bounds;
    Move((span(root.left,root.right)-span(bounds.left,bounds.right))/2,
         (span(root.top,root.bottom)-span(bounds.top,bounds.bottom))/2);
}
struct ButtonPointer {
    char prefix[0x14];
    Rect bounds;
    void center();
};
void ButtonPointer::center()
{
    Rect r=bounds;
    windowManager->pointer()->hideOnce(1);
    windowManager->pointer()->place(r.left+span(r.left,r.right)/2,r.top+span(r.top,r.bottom)/2);
    windowManager->pointer()->showOnce();
}

#pragma pack(push,1)
struct HelpButton {
    char prefix[0x90];
    unsigned char captured;
    char gap[0xa3-0x91];
    char* text;
    void set(char*);
};
#pragma pack(pop)
void HelpButton::set(char* value)
{
    if (text) freeGameObject(text);
    if (captured) {
        reinterpret_cast<Window*>(this)->ReleaseFocus();
        captured=0;
    }
    if (!*value) { text=nullptr; return; }
    unsigned bytes=1;
    while (value[bytes-1]) ++bytes;
    text=static_cast<char*>(reserveBuffer(bytes));
    __movsb(reinterpret_cast<unsigned char*>(text),reinterpret_cast<unsigned char*>(value),bytes);
}

struct DialogKeys {
    struct Ops {
        void* prefix[6];
        void (__thiscall* command)(DialogKeys*,DialogKeys*,int);
        void* gap[(0xac-0x1c)/4];
        int (__thiscall* focus)(DialogKeys*);
    } *ops;
    char reserved[0x2c-4];
    unsigned flags,id;
    DialogKeys* child;
    DialogKeys* last;
    DialogKeys* next;
    void forward(int);
    void key(int);
};
void DialogKeys::key(int ch)
{
    if (ch==9 && windowManager->InFocus()==reinterpret_cast<Window*>(this))
        child->ops->focus(child);
    if (ch!=13) { forward(ch); return; }
    for (auto* item=child;item;item=item->next) {
        if ((item->flags&0x108)==0x100 && reinterpret_cast<Entry*>(item)->visible()) {
            ops->command(this,item,100);
            return;
        }
    }
}

struct ComboPress {
    char prefix[0x2c];
    unsigned flags;
    char gap[0x84-0x30];
    Rect bounds;
    char pad[0xa8-0x94];
    int pressed;
    ListBox* list;
    void paint(Canvas*,int);
    void click(int,int);
};
void ComboPress::click(int,int y)
{
    if ((flags&8) || y<bounds.top || y>bounds.bottom) return;
    paint(panelScreen(this),0);
    pressed=1;
    panelPainter()->finish();
    list->enableList();
    list->revealList();
    paint(panelScreen(this),1);
    pressed=1;
    panelPainter()->finish();
}

struct ListBorder {
    char prefix[0x14];
    Rect bounds;
    char gap[0x88-0x24];
    int selected;
    char pad[0xe0-0x8c];
    int hideScroll;
    void paint(Canvas*,int,int);
    __forceinline Rect area() {
        Rect r=bounds;
        if (!hideScroll) r.right-=2*listInset;
        return r;
    }
    void gain();
    void lose(int);
};
void ListBorder::gain()
{
    if (!reinterpret_cast<Entry*>(this)->visible()) return;
    Rect r=area();
    reinterpret_cast<ControlBorder*>(this)->raise(panelScreen(this),r);
    auto* list=reinterpret_cast<ListBox*>(this);
    if (list->isInView(selected)) list->UpdatePaint(selected,-1);
    panelPainter()->finish();
}
void ListBorder::lose(int)
{
    if (!reinterpret_cast<Entry*>(this)->visible()) return;
    Rect r=area();
    auto* c=panelScreen(this);
    reinterpret_cast<ControlBorder*>(this)->lower(c,r);
    paint(c,reinterpret_cast<ListBox*>(this)->GetCurSel(),-1);
    panelPainter()->finish();
}
