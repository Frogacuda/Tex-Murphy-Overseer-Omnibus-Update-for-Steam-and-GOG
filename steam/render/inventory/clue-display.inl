namespace clueDisplay {
void paint(P self, raster::Region region)
{
    P manager = puzzle::manager();
    P target = views::invoke<P>(gameEntry::beginWindowPaint, manager, P{});
    CopyCanvasRegion(target, nullptr, at<int>(self, 0x14) + region.left,
                     at<int>(self, 0x18) + region.top, at<P>(self, 0x101), region);
    views::invoke(gameEntry::finishWindowPaint, manager);
}

void label(P self, int x, int y, bool score, const char *text)
{
    P canvas = at<P>(self, 0x101);
    game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(canvas);
    at<int>(canvas, 0x4c) = x;
    at<int>(canvas, 0x50) = y;
    actionIcons::rgb(canvas, score ? 255 : 0, 0, score ? 0 : 255);
    views::invoke(gameEntry::drawText, canvas, text, 0);
}
}

extern "C" void __fastcall DrawClueScore(P self, void *, unsigned char redraw)
{
    views::invoke(0x40ed31, self, int(redraw));
    char text[12];
    sprintf_s(text, "%d", int(*game<short *>(0x56773d)));
    clueDisplay::label(self, 560, 93, true, text);
    if (redraw) clueDisplay::paint(self, {540, 92, 623, 111});
}

namespace clueDisplay {
// The directory and the answers share twelve buttons. Only store the
// current page in the dialog. The selected group slot is free until entry.
static void directory(P self,int first,bool redraw)
{
    int available[82], total=0;
    for (int i=0;i<82;++i)
        if (game<P>(0x56862b)[i]==1 && game<int **>(0x53a178)[i])
            available[total++]=i;
    if (first<0 || (first && first>=total)) return;
    at<int>(self,0x1dd)=first;
    int count=at<int>(self,0x10d)=std::min(12,total-first);
    views::invoke(0x40ebef,self,int(redraw));
    for (int n=0;n<12;++n) {
        P row=views::invoke<P>(gameEntry::dialogItem,self,2201+n);
        if (row) views::dispatch(row,n<count ? 0xd0 : 0xd4);
        if (n>=count) continue;
        int group=at<int>(self,0x111+4*n)=available[first+n];
        auto text=views::invoke<char *>(gameEntry::lookupGameString,gameAbi::slot(gameSlot::resources),12000+group);
        label(self,82,145+24*n,false,text);
    }
    if (P back=views::invoke<P>(gameEntry::dialogItem,self,2213)) views::dispatch(back,first ? 0xd0 : 0xd4);
    if (P next=views::invoke<P>(gameEntry::dialogItem,self,2214)) views::dispatch(next,first+count<total ? 0xd0 : 0xd4);
    if (redraw) paint(self,{73,139,598,426});
}
}

extern "C" void __fastcall ListClues(P self, void *, unsigned char redraw)
{
    clueDisplay::directory(self,0,redraw!=0);
}

extern "C" void __fastcall RefreshClues(P self, void *, unsigned char redraw)
{
    using views::invoke;
    for (int id = 2201; id <= 2215; ++id) {
        P control = invoke<P>(gameEntry::dialogItem, self, id == 2215 ? 2093 : id);
        invoke(gameEntry::setRestore, control);
        views::dispatch(control, 0xd4);
    }
    invoke(0x40ed31, self, int(redraw));
    invoke(0x40ebef, self, int(redraw));
    invoke(0x40ee73, self, int(redraw));
    invoke(0x40efb5, self, int(redraw));
    DrawClueScore(self, nullptr, redraw);
    if (!redraw) views::dispatch(self, 0xa4);
    invoke(0x40e57d, self);
    ListClues(self, nullptr, 1);
    at<int>(self, 0x1d9) = 1;
}
