namespace pagePaint {
static bool keyMode(P canvas,bool enable) {
    auto &flags=raster::state(canvas).flags;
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
    raster::state(canvas).filled=1;
    invoke(gameEntry::drawCanvasRectangle,canvas,x,y,x+44,y+2);
    keyMode(canvas,true);
}
extern "C" void __fastcall ClearLetterBars(P self,void *,int show) {
    int *positions=game<int *>(0x53fe28), y=barY(self);
    P canvas=at<P>(self,0x101);
    raster::state(canvas).filled=1;
    actionIcons::rgb(canvas,220,220,220);
    for (int i=0;i<5;++i) invoke(gameEntry::drawCanvasRectangle,canvas,positions[i],y,positions[i]+44,y+2);
    if (show) refresh(self,{positions[0],y,positions[4]+44,y+2});
}
extern "C" void __fastcall PaintCodeDigits(P self,void *) {
    P digits=self+0x4db,old=digits+8;
    if (!memcmp(digits,old,8)) return;
    controlPaint::Paint paint(nullptr);
    P canvas=paint.canvas;
    P previous=raster::state(canvas).font;
    P font=raster::state(canvas).font=at<P>(self,0x196);
    for (int i=0;i<8;++i) {
        if (digits[i]==old[i]) continue;
        P slot=gameUI::dialogItem(self,2210+i);
        int x=at<int>(slot,0x14)+1,y=at<int>(slot,0x18)+37;
        raster::state(canvas).filled=1;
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
        raster::state(canvas).filled=0;
        invoke(gameEntry::drawCanvasRectangle,canvas,x,y,x+25,y+17);
    }
    memcpy(old,digits,8);
    raster::state(canvas).font=previous;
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
    unsigned previous=raster::state(canvas).key,color{};
    raster::state(canvas).key=*dispatch<unsigned *>(canvas,0x28,&color,255,0,255);
    bool keyed=keyMode(canvas,true);
    int w=at<int>(cursor,0x18),h=at<int>(cursor,0x1c);
    int source=abs(at<int>(cursor,0x138)*w);
    invoke(gameEntry::copyCanvasRegion,canvas,at<int>(self,point)-at<int>(cursor,0x10),
           at<int>(self,point+4)-at<int>(cursor,0x14),at<P>(cursor,12),source,0,source+w-1,h-1);
    keyMode(canvas,keyed);
    raster::state(canvas).key=previous;
}
}

namespace pagePaint {
extern "C" void __fastcall DrawCircuitPath(P self,void *,P canvas,P *path,int count) {
    if (count<2 || count==100) return;
    raster::state(canvas).filled=1;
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
