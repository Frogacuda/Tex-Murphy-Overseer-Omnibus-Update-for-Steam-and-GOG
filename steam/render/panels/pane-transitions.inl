namespace panes {
static void slide(P self,bool closing) {
    P image=at<P>(self,0x88),base=at<P>(self,0x84);
    if (!image || !base) return;
    int dim=(self[0x8c]&3)?8:12;
    int length=at<int>(base,dim), full=at<int>(image,dim);
    int steps=at<int>(self,0xe0);
    if (closing) steps=steps/2+1;
    steps=(std::max)(1,steps);
    int edge=at<int>(self,0x94)?at<int>(self,0x9c):0;
    controlPaint::MovingArt motion(image,steps>1);
    DWORD deadline=PanelClock();
    for (int i=1;i<=steps;++i) {
        int size=length*(closing?steps-i:i)/steps;
        if (!closing && i!=steps && size<=edge) continue;
        bool last=i==steps || (closing && size<=edge);
        if (last) {
            motion.clear();
            size=closing?edge:full;
        }
        paintSlice(self,image,size,last?nullptr:&motion,at<P>(self,0x10));
        deadline=PanelWait(deadline+10);
        if (last) break;
    }
}
extern "C" void __fastcall SlidePaneClosed(P self,void *,int animate) {
    if (self[0x2c]&2) return;
    bool pinned=at<int>(self,0x94)!=0;
    bool scene=animate && *game<P>(0x569630) && *game<short *>(0x567730) && !*game<P>(0x567735);
    if (scene) {
        views::invoke(0x4f6fef,gameAbi::slot(gameSlot::scene),game<P>(0x40523d),self);
        state(self)=Folding;
    }
    if (animate) slide(self,true);
    else if (pinned) paintSlice(self,at<P>(self,0x88),at<int>(self,0x9c));
    if (!pinned) at<int>(self,4)=at<int>(self,8)=0;
    if (!pinned || scene) {
        P &background=at<P>(self,0x10);
        if (background) views::dispatch(background,0x20,1);
        background=nullptr;
    }
}
extern "C" void __fastcall ShowAxisPane(P self,void *,int animate) {
    auto open=at<raster::Region>(self,0xd0);
    P &background=at<P>(self,0x10);
    bool temporary=animate && !background;
    if (temporary) {
        controlPaint::Paint paint(nullptr);
        background=views::invoke<P>(gameEntry::extractCanvasRegion,paint.canvas,open);
    }
    if (animate) {
        move(self,0xd0);
        slide(self,false);
    }
    {
        controlPaint::Paint paint(self);
        if (!animate) {
            game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(paint.canvas);
            BlitCanvas(paint.canvas,nullptr,open.left,open.top,at<P>(self,0x88));
        }
        DrawPointerFrame(at<P>(gameAbi::slot(gameSlot::rootView),0x9c),nullptr,paint.canvas,
                         at<int>(self,0x134),at<int>(self,0x138));
    }
    if (temporary && background) {
        views::dispatch(background,0x20,1);
        background=nullptr;
    }
}
}
