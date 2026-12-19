namespace pieceBoard {
using raster::Region;
using views::invoke;
using views::dispatch;
static P definition(int index) { return game<P>(0x53b8f8)+118*index; }
static void key(P canvas) {
    at<Pixel>(canvas,0xd4)=actionIcons::rgb(canvas,252,0,252);
    canvas[0x5e]|=8;
    SelectCanvasRaster(canvas,nullptr,canvas[0x5e]>>4,-1);
}
static void savedFields(P self,int count) {
    at<P>(self,0x10b0)=at<P>(self,0x10ac)+2+6*count;
    at<P>(self,0x10b4)=at<P>(self,0x10b0)+4;
}
extern "C" P __fastcall CreatePiecePuzzle(P self,void *,int index) {
    P def=definition(index);
    views::init(self,at<int>(def,0),0x52b588);
    invoke(gameEntry::closeMovie,gameAbi::slot(gameSlot::movies),0);
    *game<P>(0x5677f7)=0;
    key(itemResources::screen());
    for (int offset : {12,0x101,0x105,0x109,0x10d,0x111,0x125,0x129,0x134,0x540,0x544,
                       0x10c8,0x11f5,0x11ff,0x1203}) at<int>(self,offset)=0;
    self[0x10cc]=self[0x120a]=self[0x11fd]=self[0x11fe]=0;
    memset(self+0x117d,0,120);
    memset(self+0x548,0,50*58);
    memset(self+0x10dd,0,40*4);
    at<int>(self,0x121)=index;
    at<int>(self,0x115)=at<int>(def,0x1e);
    at<int>(self,0x119)=def[0x1c];
    at<int>(self,0x10d9)=at<int>(def,0x18);
    at<int>(self,0x138)=at<int>(def,0x72);
    P record=at<P>(self,0x10a8)=invoke<P>(0x446263,game<P>(gameSlot::profile),at<int>(def,0x23),0,0);
    if (!record) { self[0x120a]=1; return self; }
    at<P>(self,0x10ac)=record+17;
    savedFields(self,at<short>(record,17));
    auto &box=at<Region>(self,0x10b8)=at<Region>(def,0x2f);
    if (box.left>box.right) std::swap(box.left,box.right);
    if (box.top>box.bottom) std::swap(box.top,box.bottom);
    at<int>(self,0x130)=at<int>(def,0x2a);
    for (int offset : {0x101,0x105}) {
        P image=at<P>(self,offset)=game<P(__cdecl *)(P,P)>(gameEntry::loadPanelArt)(at<P>(def,4),at<P>(def,8));
        if (!image) { self[0x120a]=1; return self; }
        key(image);
    }
    P font=at<P>(self,0x540)=invoke<P>(gameEntry::findBitmapFont,gameAbi::slot(gameSlot::resources),30008);
    at<P>(at<P>(self,0x101),0x64)=at<P>(at<P>(self,0x105),0x64)=font;
    memcpy(self+0x12d,def+0x27,3);
    for (int i=0;i<3;++i) self[0x1209-i]=def[0x6f+i];
    bool timed=*game<P>(0x567691)==1;
    at<int>(self,0x10d1)=at<int>(def,timed?0x63:0x5f);
    at<int>(self,0x10d5)=at<int>(def,timed?0x6b:0x67);
    if (timed && at<int>(def,0x3f)) {
        if (P readout=views::allocate(0xe4))
            at<P>(self,0x10c8)=invoke<P>(0x41b6c0,readout,self,at<int>(def,0x3f),at<int>(def,0x43),
                at<int>(def,0x47),at<int>(def,0x4b),at<int>(def,0x4f),at<int>(def,0x53),
                at<int>(def,0x57),at<int>(def,0x5b));
    }
    invoke(gameEntry::customizeDialog,self,at<P>(self,0x101),0,0,8,16,0,0,640,480);
    return self;
}

extern "C" void __fastcall InitializeBoardPieces(P self,void *) {
    P screen=itemResources::screen(),readout=at<P>(self,0x10c8);
    Region box=at<Region>(self,0x14);
    int y=(at<int>(screen,12)-abs(box.bottom-box.top)-1)/2;
    if (readout && y && at<int>(readout,0x20)>=y) y=at<int>(readout,0x20)+1;
    dispatch(self,0xbc,(at<int>(screen,8)-abs(box.right-box.left)-1)/2,y);
    P def=definition(at<int>(self,0x121)),reader=gameAbi::slot(gameSlot::packReader);
    P archive=invoke<P>(gameEntry::openGameArchive,reader,at<P>(def,4),0);
    if (!archive) { self[0x120a]=1; return; }
    P points=self+0x13c;
    at<int>(self,0x53c)=invoke<int>(gameEntry::readArchiveMember,reader,archive,at<P>(def,0x14),&points)/4;
    int count=at<int>(self,0x119);
    P save=at<P>(self,0x10ac);
    if (!at<short>(save,0)) {
        P data=save+2;
        invoke(gameEntry::readArchiveMember,reader,archive,at<P>(def,0x10),&data);
        savedFields(self,count);
        if (def[0x22]) self[0x10cc]=1;
    }
    int area=0,longest=0;
    for (int i=0;i<at<int>(self,0x10d9);++i) {
        char name[128]{};
        _snprintf_s(name,sizeof name,_TRUNCATE,at<char *>(def,12),i);
        alignas(4) unsigned char art[64]{};
        invoke(gameEntry::initArchivePicture,art,at<P>(def,4),name,0);
        P image=at<P>(self,0x10dd+4*i)=invoke<P>(gameEntry::tgaCanvas,art,2,at<int>(screen,16));
        invoke(gameEntry::destroyTga,art);
        if (!image) { self[0x120a]=1; break; }
        int w=at<int>(image,8),h=at<int>(image,12);
        area=std::max(area,w*h);
        longest=std::max(longest,std::max(w,h));
    }
    invoke(gameEntry::closeStream,reader,archive);
    if (self[0x120a]) return;
    for (int i=0;i<count;++i) {
        P piece=self+0x548+58*i,pose=save+2+i*6;
        for (int j=0;j<def[0x1d];++j) {
            at<P>(piece,0x26+j*4)=dispatch<P>(self,0xec,i,int(def[0x1d]),j);
            piece[0x30+j]=BYTE(j);
        }
        at<int>(piece,0)=i;
        P image=at<P>(piece,4)=at<P>(piece,0x26);
        piece[0x2f]=0;
        piece[0x2e]=def[0x1d];
        piece[0x22]=def[0x22];
        int left=at<short>(pose,0),top=at<short>(pose,2);
        at<Region>(piece,8)={left,top,left+at<int>(image,8)-1,top+at<int>(image,12)-1};
        piece[0x21]=pose[4]; piece[0x23]=pose[5]; piece[0x24]=100; piece[0x25]=def[0x2e];
        if (piece[0x25]&2) dispatch(self,0xe0,piece);
        else {
            at<int>(piece,0x18)=at<short>(self,0x13c+4*i);
            at<int>(piece,0x1c)=at<short>(self,0x13e +4*i);
            piece[0x20]=BYTE(i);
        }
    }
    P canvas=at<P>(self,0x105);
    P rows=at<P>(self,0x125)=views::allocate(longest*4);
    P pixels=at<P>(self,0x129)=views::allocate(area*((at<int>(canvas,16)+7)/8));
    if (!rows || !pixels) { self[0x120a]=1; return; }
    at<P>(self,0x109)=dispatch<P>(canvas,0x18,0,0,rows,pixels);
    at<P>(self,0x109c)=at<P>(self,0x10a0)=nullptr;
    for (int i=0;i<count;++i) {
        P piece=self+0x548;
        for (int j=1;j<count && piece[0x23]!=i;++j) piece+=58;
        invoke(0x432d6b,self,piece);
        int rotation=piece[0x21];
        piece[0x21]=0;
        invoke(0x435187,self,piece,rotation,0);
    }
    at<P>(self,0x10a4)=at<P>(self,0x109c);
    invoke(0x43188d,self);
    dispatch(self,0xfc);
    invoke(gameEntry::setFocusCapture,puzzle::manager(),self,1);
    dispatch(self,0xac);
    invoke(0x4c801f,puzzle::manager(),self,101,1000);
    invoke(0x4c801f,puzzle::manager(),self,231,100);
}

extern "C" void __fastcall ShowBoardStatus(P self,void *,int show) {
    bool large=at<int>(itemResources::screen(),12)>480;
    int &width=at<int>(self,0x10cd);
    P canvas=at<P>(self,0x105);
    if (show) {
        P strings=gameAbi::slot(gameSlot::resources),font=invoke<P>(gameEntry::findBitmapFont,strings,30008);
        char label[76]{};
        invoke(gameEntry::getString,strings,77,label,75);
        width=invoke<int>(gameEntry::bitmapTextWidth,font,label);
        auto draw=[&](P target,int y) {
            P old=at<P>(target,0x64);
            at<P>(target,0x64)=font;
            if (!large) {
                actionIcons::rgb(target,0,0,0);
                at<int>(target,0x58)=1;
                invoke(gameEntry::drawCanvasRectangle,target,0,y,width+9,y+19);
            }
            actionIcons::rgb(target,0,148,252);
            invoke(gameEntry::copyBitmapText,target,5,y,label);
            at<P>(target,0x64)=old;
        };
        if (large) { controlPaint::Paint paint(nullptr); draw(paint.canvas,580); }
        else draw(canvas,460);
        invoke(0x4da4b2,strings,font);
    } else {
        controlPaint::Paint paint(nullptr);
        if (large) {
            key(paint.canvas);
            at<int>(paint.canvas,0x58)=1;
            actionIcons::rgb(paint.canvas,0,0,0);
            invoke(gameEntry::drawCanvasRectangle,paint.canvas,0,580,width+9,599);
        } else {
            Region r{0,460,width+9,479};
            CopyCanvasRegion(canvas,nullptr,0,460,at<P>(self,0x101),r);
            CopyCanvasRegion(paint.canvas,nullptr,at<int>(self,0x14),at<int>(self,0x18)+460,canvas,r);
        }
    }
    self[0x10cc]=BYTE(show!=0);
}

extern "C" void __fastcall PaintPuzzleMatte(P self,void *) {
    P screen=itemResources::screen();
    if (at<int>(screen,12)==480) return;
    controlPaint::Paint paint(nullptr);
    P canvas=paint.canvas;
    int right=at<int>(screen,8)-1,bottom=at<int>(screen,12)-1;
    auto r=at<Region>(self,0x14);
    actionIcons::rgb(canvas,0,0,0);
    at<int>(canvas,0x58)=1;
    SelectCanvasRaster(canvas,nullptr,0,-1);
    if (r.top>0) invoke(gameEntry::drawCanvasRectangle,canvas,0,0,right,r.top-1);
    if (r.left>0) invoke(gameEntry::drawCanvasRectangle,canvas,0,r.top,r.left-1,r.bottom);
    if (r.right<right) invoke(gameEntry::drawCanvasRectangle,canvas,r.right+1,r.top,right,r.bottom);
    if (r.bottom<bottom) invoke(gameEntry::drawCanvasRectangle,canvas,0,r.bottom+1,right,bottom);
    at<int>(canvas,0x58)=0;
    actionIcons::rgb(canvas,32,32,32);
    invoke(gameEntry::drawCanvasRectangle,canvas,r.left-1,r.top-1,r.right+1,r.bottom+1);
}
}
