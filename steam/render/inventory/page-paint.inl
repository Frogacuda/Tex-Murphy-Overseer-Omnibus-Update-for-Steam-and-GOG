namespace pagePaint {
using views::invoke;
using views::dispatch;
using raster::Region;

static Region local(P self, Region box) {
    if (box.right<box.left) std::swap(box.right,box.left);
    if (box.bottom<box.top) std::swap(box.bottom,box.top);
    int x = at<int>(self,0x14), y = at<int>(self,0x18);
    return {box.left-x,box.top-y,box.right-x,box.bottom-y};
}
static void refresh(P self,Region box) {
    controlPaint::Paint paint(nullptr);
    invoke(gameEntry::copyCanvasRegion,paint.canvas,at<int>(self,0x14)+box.left,at<int>(self,0x18)+box.top,at<P>(self,0x101),box);
}
extern "C" void __fastcall PaintAnswerPage(P self,void *,int show) {
    int count = at<int>(self,0xc93);
    if (!count) return;
    P canvas = at<P>(self,0x101);
    invoke(gameEntry::clearPageArea,self,canvas);
    actionIcons::rgb(canvas,208,208,208);
    int page = at<int>(self,0xc8b), lines = at<int>(self,0xc9b);
    for (int row=0, i=page*lines; row<lines && i<count; ++row,++i) {
        P text = at<P>(self,0xab7+4*i);
        if (!text) break;
        invoke(gameEntry::copyBitmapText,canvas,100,85+20*row,text);
    }
    at<int>(canvas,0x58)=0;
    auto button = [&](int id,bool enabled,P text) {
        P child = invoke<P>(gameEntry::dialogItem,self,id);
        if (!child) return;
        if (!enabled) return invoke(gameEntry::disableWindow,child);
        Region r = local(self,at<Region>(child,0x14));
        actionIcons::rgb(canvas,0,192,0);
        invoke(gameEntry::copyBitmapText,canvas,r.left+4,r.top+3,text);
        invoke(gameEntry::drawCanvasRectangle,canvas,r);
        invoke(gameEntry::enableWindow,child);
    };
    button(2096,page>0,self+0xc47);
    button(2095,page<at<int>(self,0xc8f),self+0xc65);
    if (show) refresh(self,*game<Region *>(0x564b38));
}

extern "C" void __fastcall PaintTabFace(P self,void *,int tab,int state) {
    if (tab<0) return;
    P child = invoke<P>(gameEntry::dialogItem,self,2700+tab);
    if (!child) return;
    P sheet = at<P>(self,0x139+8*tab);
    int w=at<int>(sheet,8), h=at<int>(sheet,12)/2;
    int x=at<int>(child,0x14)-at<int>(self,0x14), y=at<int>(child,0x18)-at<int>(self,0x18);
    invoke(gameEntry::copyCanvasRegion,at<P>(self,0x101),x,y,sheet,0,state*h,w-1,state*h+h-1);
    refresh(self,{x,y,x+w-1,y+h-1});
}

extern "C" void __fastcall SelectMenuNote(P self,void *,int index) {
    auto &current=at<int>(self,0x5fd);
    if (current==index) return;
    P child = index<0 ? self : invoke<P>(gameEntry::dialogItem,self,2350+index);
    if (child) dispatch(child,0xac);
    P panel = invoke<P>(gameEntry::dialogItem,self,2044);
    current=index;
    if (!panel) return;
    Region r=local(self,at<Region>(panel,0x14));
    P canvas=at<P>(self,0x101);
    actionIcons::rgb(canvas,252,228,188);
    at<int>(canvas,0x58)=1;
    invoke(gameEntry::drawCanvasRectangle,canvas,r);
    if (index>=0) {
        int length{},width{},y=r.top+3;
        unsigned char note[301]{};
        game<void(__cdecl *)(int,int,P,int,int *)>(0x48fd30)(300+10*index,-1,note,300,&length);
        P font=at<P>(canvas,0x68)=at<P>(self,0x605);
        actionIcons::rgb(canvas,8,8,8);
        using Wrap=P(__cdecl *)(P,int,int,P,int *,P,int);
        for (P text=note; text && *text;) {
            unsigned char line[301]{};
            P next=game<Wrap>(gameEntry::wrapMovieCaption)(text,r.right-r.left-3,0,line,&width,font,1);
            at<int>(canvas,0x4c)=r.left+4;
            at<int>(canvas,0x50)=y;
            invoke(gameEntry::drawText,canvas,line,0);
            y+=at<P>(font,0)[9]+(text==note?6:0);
            if (next==text) break;
            text=next;
        }
    }
    refresh(self,r);
}

extern "C" void __fastcall DrawAnswerGlyph(P self,void *,P item) {
    int index=at<int>(item,0x1c)-2200;
    char text[]={char(self[0x4db+index]),0};
    controlPaint::Paint paint(nullptr);
    P canvas=paint.canvas;
    auto &flags=at<unsigned short>(canvas,0x5e);
    flags|=8;
    invoke(gameEntry::selectCanvasRaster,canvas,(flags>>4)&15,-1);
    unsigned color{};
    at<unsigned>(canvas,0xd4)=*dispatch<unsigned *>(canvas,0x28,&color,252,0,252);
    actionIcons::rgb(canvas,240,240,240);
    P font=at<P>(canvas,0x68)=at<P>(self,0x4e1);
    Region r=at<Region>(item,8);
    int w=invoke<int>(0x4b434c,font,int(BYTE(text[0])),0);
    at<int>(canvas,0x4c)=r.left+(abs(r.right-r.left)+1-w)/2;
    at<int>(canvas,0x50)=r.top+15;
    invoke(gameEntry::copyCanvasRegion,canvas,r.left,r.top,at<P>(self,0x101),local(self,r));
    invoke(gameEntry::drawText,canvas,text,0);
}

extern "C" void __fastcall PaintChoiceNotes(P self,void *,int reload) {
    if (reload) invoke(0x476f41,self);
    P canvas=at<P>(self,0xe8);
    auto &flags=at<unsigned short>(canvas,0x5e);
    flags&=~8u;
    invoke(gameEntry::selectCanvasRaster,canvas,(flags>>4)&15,-1);
    invoke(gameEntry::blitCanvas,canvas,0,0,at<P>(self,0x84));
    invoke(0x477518,self,canvas);
    int page=at<int>(self,0x13c),previous=-1;
    if (page>=at<int>(self,0x138)) return;
    for (int row=0,i=page*12;row<12 && i<at<int>(self,0x134);++row,++i) {
        int id=at<int>(self,0x344+4*i);
        if (id!=-1) {
            int x=game<int *>(0x53fbb8)[row*2],y=game<int *>(0x53fbbc)[row*2];
            char line[512]{};
            _snprintf_s(line,sizeof line,_TRUNCATE,"   %s",at<char *>(self,0x144+4*i));
            actionIcons::rgb(canvas,40,40,40);
            invoke(0x476dc8,self,canvas,x,y,line);
            if (previous!=id) {
                invoke(0x476dc8,self,canvas,x,y,game<P>(0x53fdec));
                if (invoke<int>(0x46b1f7,gameAbi::slot(gameSlot::chapter),id)) {
                    actionIcons::rgb(canvas,128,0,0);
                    invoke(0x476dc8,self,canvas,x,y,game<P>(0x53fdf0));
                }
            }
        }
        previous=id;
    }
}
}

namespace pagePaint {
static bool keyMode(P canvas,bool enable) {
    auto &flags=at<unsigned short>(canvas,0x5e);
    bool old=(flags&8)!=0;
    flags=(flags&~8)|(enable?8:0);
    invoke(gameEntry::selectCanvasRaster,canvas,(flags>>4)&15,-1);
    return old;
}
static int barY(P self) { return 350+91*at<int>(self,0x4e5); }
extern "C" void __fastcall HighlightLetterBar(P self,void *,int mode) {
    int x=at<int>(self,0x14)+game<int *>(0x53fe28)[at<int>(self,0x4e9)];
    int y=at<int>(self,0x18)+barY(self);
    controlPaint::Paint paint(nullptr);
    P canvas=paint.canvas;
    if (!mode || (mode==-1 && !at<int>(self,0x4ed))) actionIcons::rgb(canvas,100,100,100);
    else actionIcons::rgb(canvas,255,255,0);
    keyMode(canvas,false);
    at<int>(canvas,0x58)=1;
    invoke(gameEntry::drawCanvasRectangle,canvas,x,y,x+44,y+2);
    keyMode(canvas,true);
}
extern "C" void __fastcall ClearLetterBars(P self,void *,int show) {
    int *positions=game<int *>(0x53fe28), y=barY(self);
    P canvas=at<P>(self,0x101);
    at<int>(canvas,0x58)=1;
    actionIcons::rgb(canvas,220,220,220);
    for (int i=0;i<5;++i) invoke(gameEntry::drawCanvasRectangle,canvas,positions[i],y,positions[i]+44,y+2);
    if (show) refresh(self,{positions[0],y,positions[4]+44,y+2});
}
extern "C" void __fastcall PaintCodeDigits(P self,void *) {
    P digits=self+0x4db,old=digits+8;
    if (!memcmp(digits,old,8)) return;
    controlPaint::Paint paint(nullptr);
    P canvas=paint.canvas;
    P previous=at<P>(canvas,0x64);
    P font=at<P>(canvas,0x64)=at<P>(self,0x196);
    for (int i=0;i<8;++i) {
        if (digits[i]==old[i]) continue;
        P slot=invoke<P>(gameEntry::dialogItem,self,2210+i);
        int x=at<int>(slot,0x14)+1,y=at<int>(slot,0x18)+37;
        at<int>(canvas,0x58)=1;
        actionIcons::rgb(canvas,0,0,0);
        if (digits[i]==254) {
            invoke(gameEntry::drawCanvasRectangle,canvas,x,y,x+25,y+17);
            continue;
        }
        invoke(gameEntry::drawCanvasRectangle,canvas,x+1,y+1,x+24,y+16);
        actionIcons::rgb(canvas,0,192,0);
        if (digits[i]<128) {
            char text[]={'-',char(digits[i]),'-',0};
            int width=invoke<int>(gameEntry::bitmapTextWidth,font,text);
            invoke(gameEntry::copyBitmapText,canvas,x+(26-width)/2,y+2,text);
        }
        at<int>(canvas,0x58)=0;
        invoke(gameEntry::drawCanvasRectangle,canvas,x,y,x+25,y+17);
    }
    memcpy(old,digits,8);
    at<P>(canvas,0x64)=previous;
}
extern "C" void __fastcall ShowAxisCursor(P self,void *,int show) {
    if (!show) return;
    invoke(0x406656,self,1);
    int mode=at<int>(self,0x90);
    if (mode!=5 && mode!=6) return;
    int point=at<int>(self,0x120)?0x144:0x134;
    controlPaint::Paint paint(nullptr);
    P cursor=at<P>(gameAbi::slot(gameSlot::rootView),0x9c);
    if (!at<int>(cursor,0x24)) return;
    P canvas=paint.canvas;
    unsigned previous=at<unsigned>(canvas,0xd4),color{};
    at<unsigned>(canvas,0xd4)=*dispatch<unsigned *>(canvas,0x28,&color,255,0,255);
    bool keyed=keyMode(canvas,true);
    int w=at<int>(cursor,0x18),h=at<int>(cursor,0x1c);
    int source=abs(at<int>(cursor,0x138)*w);
    invoke(gameEntry::copyCanvasRegion,canvas,at<int>(self,point)-at<int>(cursor,0x10),
           at<int>(self,point+4)-at<int>(cursor,0x14),at<P>(cursor,12),source,0,source+w-1,h-1);
    keyMode(canvas,keyed);
    at<unsigned>(canvas,0xd4)=previous;
}
}

namespace pagePaint {
extern "C" void __fastcall DrawCircuitPath(P self,void *,P canvas,P *path,int count) {
    if (count<2 || count==100) return;
    at<int>(canvas,0x58)=1;
    actionIcons::rgb(canvas,0,252,0);
    bool screen=canvas==itemResources::screen();
    int left=161+(screen?at<int>(self,0x14):0),top=88+(screen?at<int>(self,0x18):0);
    int x{},y{};
    for (int i=0;i<count;++i) {
        int cell=int((path[i]-(self+0x120b))/3);
        int nx=left+21*(cell%16),ny=top+21*(cell/16);
        if (i && nx==x) invoke(gameEntry::drawCanvasRectangle,canvas,x-1,(std::min)(y,ny),x+1,(std::max)(y,ny));
        else if (i) invoke(gameEntry::drawCanvasRectangle,canvas,(std::min)(x,nx),y-1,(std::max)(x,nx),y+1);
        x=nx; y=ny;
    }
}
extern "C" void __fastcall SelectButtonFrame(P self,void *,int frame) {
    P image=at<P>(self,0x8c);
    int columns=at<int>(self,0xd3),rows=at<int>(self,0xd7);
    if (!image || columns<=0 || rows<=0) return;
    if (frame>=at<int>(self,0xc7)) frame=0;
    bool across=at<int>(self,0xcf)!=0;
    int w=at<int>(image,8)/columns,h=at<int>(image,12)/rows;
    int x=w*(across?frame%columns:frame/rows),y=h*(across?frame/columns:frame%rows);
    at<Region>(self,0xef)={x,y,x+w-1,y+h-1};
}
extern "C" void __fastcall FlashAnswer(P self,void *) {
    P image=at<P>(self,0x4f0);
    if (!image) return;
    int w=at<int>(image,8),h=at<int>(image,12)/2;
    invoke(gameEntry::hidePointerView,puzzle::cursor(),1);
    for (int i=0;i<6;++i) {
        int y=(i&1)?0:h;
        {
            controlPaint::Paint paint(nullptr);
            invoke(gameEntry::copyCanvasRegion,paint.canvas,at<int>(self,0x14)+125,at<int>(self,0x18)+196,image,0,y,w-1,y+h-1);
        }
        if (i!=5) game<void(__cdecl *)(int,int)>(gameEntry::waitPuzzleInput)(300,2);
    }
    invoke(gameEntry::showGamePointer,puzzle::cursor());
}
}
