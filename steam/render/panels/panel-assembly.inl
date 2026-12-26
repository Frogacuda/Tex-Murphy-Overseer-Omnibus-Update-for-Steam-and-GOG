namespace gamePanels {
using views::invoke;
using raster::Region;

static void open(P self,P parent,unsigned table)
{
    at<Region>(self,0x14) = {};
    at<P>(self,0) = game<P>(0x52a000);
    at<int>(self,12) = 0;
    invoke(0x4bec1f,self,0,0,0,0,parent,-1,0);
    at<P>(self,0) = game<P>(table);
}

extern "C" P __fastcall InitGamePanels(P self,void *)
{
    P parent = gameView::windows().root;
    open(self,parent,0x52ad58);
    Region box = at<Region>(parent,0x14);
    invoke(gameEntry::windowSize,self,box.right,box.bottom,1);
    at<int>(self,0xa8) = 0;
    at<int>(self,0xa4) = 0xabcd;
    bool high = raster::state(gameView::windows().screen).height==600;
    P button = views::allocate(0x128);
    if (button) button = Caption(button,nullptr,captionCenter(520),5,520,105,self);
    at<P>(self,0xc4) = button;
    if (button) gameUI::disableWindow(button);
    auto child = [&](int field,int size,int constructor,bool disabled=false) {
        P panel = views::allocate(size);
        if (panel) panel = invoke<P>(constructor,panel,self);
        at<P>(self,field) = panel;
        if (disabled && panel) gameUI::disableWindow(panel);
    };
    child(0xbc,0x154,0x47d42a);
    child(0xb4,0xf4,0x407600);
    child(0xb8,0x138,0x43c8d0);
    child(0xc0,0x148,0x439f00);
    child(0xb0,0x2b2,0x42c220,true);
    child(0xac,0x544,0x476850,true);
    at<int>(self,0x84) = at<int>(self,0x98) = 0;
    auto pointer = [](int path,int frames,int hotspot,int delay) {
        P storage = views::allocate(0x13c);
        return storage ? InitPictureStrip(storage,nullptr,game<char *>(path),frames,hotspot,hotspot,delay,1) : nullptr;
    };
    at<P>(self,0xa0) = pointer(0x53ad88,7,9,2);
    at<P>(self,0x9c) = pointer(high ? 0x53ad98 : 0x53ada8,1,high ? 12 : 10,1);
    invoke(0x4befb9,self);
    invoke(0x4c0811,self);
    return self;
}

static bool visibleRow(int flags,int i)
{
    if (i==1 || i==2) return (flags&1)!=0;
    if (i==3 || i==4) return (flags&0x42)==2;
    return true;
}

extern "C" P __fastcall CreatePuzzleReadout(P self,void *,P owner,int mode,int base,int rate,
                                            int low,int high,int seconds,int fontId,int flags)
{
    open(self,owner,0x52ac78);
    at<Region>(self,0xb4) = {};
    at<int>(self,0xc4) = fontId;
    P strings = gameAbi::slot(gameSlot::resources);
    P font = at<P>(self,0xc8) = invoke<P>(gameEntry::findBitmapFont,strings,fontId);
    if (!*game<P>(0x53acd0)) {
        constexpr int targets[] = {0x563e28,0x563d78,0x563db8,0x563e00,0x563dd8,0x563d98};
        for (int i=0;i<6;++i) gameUI::getString(strings,53+i,game<P>(targets[i]),30);
        *game<P>(0x53acd0) = 1;
    }
    at<int>(self,0xd8) = mode;
    at<int>(self,0x84) = base;
    at<int>(self,0x8c) = rate;
    at<int>(self,0x90) = low;
    at<int>(self,0x94) = high;
    at<int>(self,0xa4) = seconds;
    at<int>(self,0xcc) = flags&~128;
    auto measure = [font](P text) { return invoke<int>(gameEntry::bitmapTextWidth,font,text); };
    int labels = 0, rows = 0;
    for (int i=0;i<6;++i) if (visibleRow(flags,i)) {
        labels = std::max(labels,measure(game<P *>(0x53acd8)[i]));
        ++rows;
    }
    at<int>(self,0xd0) = 6;
    at<int>(self,0xd4) = labels+14;
    int digits = *game<int *>(0x563df8) = measure(game<P>(0x53acc0));
    int timeWidth = *game<int *>(0x563e20) = flags&64 ? 0 : measure(game<P>(0x53acc8));
    int width = labels+20+std::max(digits+10,visibleRow(flags,3) ? timeWidth : 0);
    int screen = raster::state(gameView::windows().screen).width;
    at<Region>(self,0x14) = at<Region>(self,0xb4) = Region{screen-width,0,screen-1,rows*at<short>(font,19)+9};
    return self;
}

static bool update(P self,int flags,int repaint)
{
    bool dirty = (repaint&3)!=0;
    auto advance = [&](int field,int amount,int limit) {
        at<int>(self,field) = std::min(limit,at<int>(self,field)+amount);
        at<int>(self,field+4) = std::max(0,at<int>(self,field+4)-amount);
        dirty = true;
    };
    if (!dirty && (flags&2)) {
        int delta = at<int>(self,0xe0)-at<int>(self,0xdc);
        if (delta) {
            advance(0xa8,delta,35999);
            at<int>(self,0xdc) += delta;
        }
    }
    if (int moves = at<int>(self,0xa0)) {
        advance(0x98,moves,9999);
        at<int>(self,0xa0) = 0;
    }
    return dirty;
}

extern "C" void __fastcall PaintPuzzleReadout(P self,void *,P canvas,int repaint)
{
    int flags = at<int>(self,0xcc);
    if (!(flags&128) || *game<P>(0x567691)!=1 || !update(self,flags,repaint)) return;
    P manager = puzzle::manager();
    bool primary = canvas==gameView::windows(manager).screen;
    if (primary) invoke(gameEntry::beginWindowPaint,manager,P{});
    P font = at<P>(self,0xc8), saved = raster::state(canvas).font;
    Pixel key = raster::state(canvas).key;
    unsigned short mode = raster::state(canvas).flags;
    raster::state(canvas).font = font;
    invoke(gameEntry::selectCanvasRaster,canvas,0,-1);
    raster::state(canvas).key = actionIcons::rgb(canvas,0,0,0);
    canvas[0x5e] &= ~8;
    invoke(gameEntry::selectCanvasRaster,canvas,canvas[0x5e]>>4,-1);
    Region box = at<Region>(self,0xb4);
    if (repaint&2) {
        raster::state(canvas).filled = 1;
        actionIcons::rgb(canvas,0,0,0);
        invoke(gameEntry::drawCanvasRectangle,canvas,box);
        raster::state(canvas).filled = 0;
        actionIcons::rgb(canvas,0,148,252);
        for (int i=1;i<=2;++i)
            invoke(gameEntry::drawCanvasRectangle,canvas,box.left+i,box.top+i,box.right-i,box.bottom-i);
    }
    invoke(0x41bf35,self);
    int y = box.top+5, x = box.left+at<int>(self,0xd4);
    constexpr int fields[] = {0x88,0x98,0x9c,0xa8,0xac,0xb0};
    for (int i=0;i<6;++i) {
        if (!visibleRow(flags,i)) continue;
        P color = game<P>(0x53acf0)+6*i;
        if (repaint&2) {
            actionIcons::rgb(canvas,color[0],color[1],color[2]);
            invoke(gameEntry::copyBitmapText,canvas,box.left+at<int>(self,0xd0),y,game<P *>(0x53acd8)[i]);
        }
        actionIcons::rgb(canvas,color[3],color[4],color[5]);
        int value = at<int>(self,fields[i]);
        if (i==3 || i==4) invoke(0x41bc4a,self,canvas,x,y,value);
        else {
            if (i==5) value += at<int>(self,0x88);
            char text[24];
            sprintf_s(text,"%d  ",value);
            invoke(gameEntry::copyBitmapText,canvas,x,y,text);
        }
        y += at<short>(font,19);
    }
    raster::state(canvas).font = saved;
    raster::state(canvas).key = key;
    raster::state(canvas).flags = mode;
    invoke(gameEntry::selectCanvasRaster,canvas,(mode>>4)&15,-1);
    if (primary) invoke(gameEntry::finishWindowPaint,manager);
}
}

extern "C" void __fastcall ShowChapterArtwork(P self,void *,int index)
{
    using views::dispatch;
    if (unsigned(index)>=6) index = 0;
    P &art = at<P>(self,0x84);
    art = LoadPanelArt(game<char *>(0x53adb8),game<char *>(0x53ad38)+13*index);
    if (!art) return;
    P screen = gameView::windows().screen;
    int x = (at<int>(screen,8)-at<int>(art,8))/2;
    int y = (at<int>(screen,12)-at<int>(art,12))/2;
    {
        controlPaint::Paint paint(nullptr);
        P canvas = paint.canvas;
        raster::state(canvas).ink = *game<Pixel *>(0x594058);
        raster::state(canvas).filled = 1;
        bool low = at<int>(screen,12)==480;
        TitleBackdrop(canvas,nullptr,0,0,low ? 640 : 800,low ? 480 : 600);
        auto r = at<raster::Region>(art,0x20);
        TitleArt(canvas,nullptr,x,y,art,r.left,r.top,r.right,r.bottom);
    }
    P root = gameAbi::slot(gameSlot::rootView);
    for (int offset : {0xb4,0xc0,0xb8,0xbc})
        if (P panel = at<P>(root,offset)) dispatch(panel,0xa8,0);
    if (art) dispatch(art,0x20,1);
    art = nullptr;
}

extern "C" void __fastcall PaintMeridiem(P self,void *,P choice)
{
    P canvas = at<P>(self,0x101);
    int x = at<int>(choice,0x14), y = at<int>(choice,0x18);
    auto area = *game<raster::Region *>(0x5643f8);
    if (area.left>area.right) std::swap(area.left,area.right);
    if (area.top>area.bottom) std::swap(area.top,area.bottom);
    area.left += x;
    area.right += x;
    area.top += y;
    area.bottom += y;
    raster::state(canvas).filled = 1;
    actionIcons::rgb(canvas,0,0,0);
    views::invoke(gameEntry::drawCanvasRectangle,canvas,area);
    P text = self+(at<int>(choice,0x1c)<12 ? 0x54c : 0x556);
    P font = raster::state(canvas).font = at<P>(self,0x196);
    int width = views::invoke<int>(gameEntry::bitmapTextWidth,font,text);
    actionIcons::rgb(canvas,255,87,21);
    views::invoke(gameEntry::copyBitmapText,canvas,x+(43-width)/2,y,text);
    views::dispatch(self,0xf0,area);
}
