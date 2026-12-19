namespace panes {
extern "C" void __fastcall SlidePaneClosed(P self,void *,int animate) {
    if (self[0x2c]&2) return;
    bool pinned=at<int>(self,0x94)!=0;
    bool scene=animate && *game<P>(0x569630) && *game<short *>(0x567730) && !*game<P>(0x567735);
    if (scene) {
        views::invoke(0x4f6fef,gameAbi::slot(gameSlot::scene),game<P>(0x40523d),self);
        state(self)=Folding;
    }
    if (animate) slide(self,at<P>(self,0x88),true,at<P>(self,0x10));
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
        slide(self,at<P>(self,0x88),false,background);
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
