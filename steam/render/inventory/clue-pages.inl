namespace cluePages {
using views::invoke;
using views::dispatch;

extern "C" P __fastcall InitHintBook(P self,void *)
{
    invoke(gameEntry::initGameDialog,self,1032,0,0);
    at<P>(self,0) = game<P>(0x52a5b8);
    at<int>(self,0x225) = 1;
    at<P>(self,0x105) = nullptr;
    auto load = game<P(__cdecl *)(P,P)>(gameEntry::loadPanelArt);
    P page = at<P>(self,0x101) = load(game<P>(0x53a654),game<P>(0x53a648));
    if (!page) return self;
    P mark = at<P>(self,0x105) = load(game<P>(0x53a66c),game<P>(0x53a660));
    if (!mark) return self;
    at<int>(self,0x225) = 0;
    for (P art : {page,mark}) {
        controlPaint::enableTransparency(art);
        at<Pixel>(art,0xd4) = actionIcons::rgb(art,252,0,252);
    }
    --*game<short *>(0x56773d);
    *game<P>(0x569631) = 1;
    invoke(gameEntry::customizeDialog,self,page,0,0,8,16,0,0,640,480);
    at<P>(page,0x68) = at<P>(self,0x109) = *game<P *>(0x53e860);
    return self;
}

static void enable(P self,int control,bool active)
{
    if (P child = invoke<P>(gameEntry::dialogItem,self,control)) dispatch(child,active ? 0xd0 : 0xd4);
}

static void wrap(P self,int clue,int &row,P canvas)
{
    char *text = invoke<char *>(gameEntry::lookupGameString,gameAbi::slot(gameSlot::resources),13000+clue);
    using Wrap = char *(__cdecl *)(char *,int,int,char *,int *,P,int);
    int left = at<int>(self,0x14), top = at<int>(self,0x18)+144;
    if (canvas) {
        game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(canvas);
        BlitCanvas(canvas,nullptr,left+34,top+24*row,at<P>(self,0x105));
    }
    do {
        char line[512]{};
        int pixels = 0;
        char *next = text ? game<Wrap>(gameEntry::wrapMovieCaption)(text,515,0,line,&pixels,at<P>(self,0x109),1) : nullptr;
        if (canvas) {
            at<int>(canvas,0x4c) = left+78;
            at<int>(canvas,0x50) = top+24*row;
            actionIcons::rgb(canvas,0,255,0);
            invoke(gameEntry::drawText,canvas,line,0);
        }
        ++row;
        if (!next || next<=text) break;
        text = next;
    } while (*text && row<12);
}

extern "C" void __fastcall PaintCluePage(P self,void *,int index)
{
    int &count = at<int>(self,0x21d);
    count = 0;
    invoke(0x40efb5,self,1);
    int group = at<int>(self,0x111+4*at<int>(self,0x1dd));
    int *clues = at<int *>(self,0x221) = game<int **>(0x53a178)[group];
    while (clues[count]!=-1) ++count;
    // The selected clue persists across pages. Its button only belongs to
    // the page that actually displays it. Completed pages have no button.
    at<int>(self,0x215) = -1;
    const int start = index;
    int row = 0;
    while (index<count && row<12) {
        if (!CaptionFitsPanel(self,nullptr,index,row,515)) { row=12; break; }
        int clue = clues[index];
        BYTE flags = game<P>(0x56822b)[clue];
        if (flags&1) {
            invoke(gameEntry::clearPanelMark,self,row);
            controlPaint::Paint paint(nullptr);
            wrap(self,clue,row,paint.canvas);
        } else if (flags&2) {
            invoke(gameEntry::clearPanelMark,self,row);
            PaintPanelAnswer(self,nullptr,&index,&row);
            at<int>(self,0x219) = at<int>(self,0x211) = 1;
            continue;
        } else {
            if (!at<int>(self,0x219) || at<int>(self,0x20d)==index) {
                at<int>(self,0x219) = 1;
                at<int>(self,0x211) = 0;
                at<int>(self,0x215) = row;
                at<int>(self,0x20d) = index;
                enable(self,2201+row,true);
            } else invoke(gameEntry::clearPanelMark,self,row);
            wrap(self,clue,row,nullptr);
        }
        ++index;
    }
    enable(self,2214,row>=12 && index<count && index>start && at<int>(self,0x209)<39);
    invoke(0x40fe22,self,index);
}

extern "C" void __fastcall SelectClueControl(P self,void *,P child,int)
{
    int id = at<int>(child,0x24);
    int &groups = at<int>(self,0x1d9);
    if (id==1 || id==2) {
        invoke(gameEntry::endDialog,self,0);
        return;
    }
    if (id==9) dispatch(self,0x14);
    else if (id>=2201 && id<=2212) {
        if (groups) {
            if (id-2201 >= at<int>(self,0x10d)) return;
            at<int>(self,0x1dd) = id-2201;
            enable(self,2213,false);
            enable(self,2214,false);
            groups = 0;
            invoke(0x40f200,self);
        } else {
            int index = at<int>(self,0x20d);
            int row = at<int>(self,0x215);
            int *clues = at<int *>(self,0x221);
            if (row != id-2201 || !clues || index < 0 || index >= at<int>(self,0x21d)) return;
            int clue = clues[index];
            if (unsigned(clue) >= 1024 || (game<P>(0x56822b)[clue]&3)) return;
            // Consume the offer before redrawing. Repeated input must not
            // reveal the same clue or charge the player twice.
            at<int>(self,0x215) = -1;
            game<void(__cdecl *)(int)>(0x40fcff)(clue);
            game<P>(0x56822b)[clue] |= 2;
            *game<short *>(0x56773d) -= 4;
            *game<P>(0x569631) = 1;
            DrawClueScore(self,nullptr,1);
            enable(self,2201+row,false);
            invoke(gameEntry::clearPanelMark,self,row);
            PaintPanelAnswer(self,nullptr,&index,&row);
        }
    } else if (id==2093 && !groups) {
        groups = 1;
        RefreshClues(self,nullptr,1);
    } else if (groups && (id==2213 || id==2214)) {
        clueDisplay::directory(self,at<int>(self,0x1dd)+(id==2213 ? -12 : 12),true);
    } else if (id==2213 || id==2214) {
        int depth = at<int>(self,0x209);
        if (depth < 2 || depth > 40 || (id==2213 && depth==2)) return;
        if (id==2214 && (depth==40 || invoke<int>(0x40fdf9,self)>=at<int>(self,0x21d))) return;
        for (int n=2201;n<=2212;++n) enable(self,n,false);
        invoke(0x40ebef,self,1);
        PaintCluePage(self,nullptr,invoke<int>(id==2213 ? 0x40fdc6 : 0x40fdf9,self));
        if (id==2214 || at<int>(self,0x209)<=2) enable(self,2213,id==2214);
    } else return;
    dispatch(self,0xac);
}
}
