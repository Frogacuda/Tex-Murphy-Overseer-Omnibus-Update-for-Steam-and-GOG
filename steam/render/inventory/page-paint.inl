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
