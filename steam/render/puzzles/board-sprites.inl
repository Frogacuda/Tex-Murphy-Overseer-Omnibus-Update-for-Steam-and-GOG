namespace actorGrid {
extern "C" void __fastcall RefreshBoardSprites(P self,void *) {
    controlPaint::Paint paint(nullptr);
    for (P actor=at<P>(self,0x7a5);actor;actor=at<P>(actor,0x69)) {
        int x=at<int>(actor,4),y=at<int>(actor,8);
        Region r=at<Region>(actor,0x34);
        if (r.left>r.right) std::swap(r.left,r.right);
        if (r.top>r.bottom) std::swap(r.top,r.bottom);
        int shift=(r.right-r.left+1)*at<int>(actor,0x1c);
        invoke(gameEntry::copyCanvasRegion,at<P>(self,0x105),x,y,at<P>(actor,0x20),
               Region{r.left+shift,r.top,r.right+shift,r.bottom});
        Region &bounds=at<Region>(actor,0x24),previous=bounds;
        bounds={r.left+x,r.top+y,r.right+x,r.bottom+y};
        Region dirty=bounds;
        if (actor[0x61]&4) actor[0x61]&=~4;
        else invoke<Region *>(0x492b59,self,&dirty,bounds,previous);
        invoke(0x49661c,self,dirty);
    }
    invoke(0x493b27,self);
    invoke(0x49667b,self);
    invoke(0x492f03,self,1);
    invoke(0x49324b,self,1);
}

static void stepActor(P self,P actor) {
    int &delay=at<int>(actor,0x48), &frame=at<int>(actor,0x4c);
    int count=at<int>(actor,0x44), &x=at<int>(actor,4);
    bool alternate=at<int>(actor,0)!=0;
    switch (at<int>(actor,12)) {
    case 2: {
        if (--delay) return;
        if (++frame==count) return invoke(0x492e24,self,actor);
        invoke(0x492a33,self,actor);
        at<int>(actor,0x1c)=actor[0x50+frame];
        auto step=game<int *>(alternate?0x5407f8:0x5408a8)+3*frame;
        x+=step[2];
        delay=step[0];
        break;
    }
    case 0: {
        if (!(actor[0x61]&2)) return;
        if (delay>1) { --delay; return; }
        if (!invoke<int>(0x492806,self,actor)) return;
        --delay;
        auto step=game<int *>(alternate?0x540810:0x5408b8)+3*frame;
        invoke(0x492a33,self,actor);
        int direction=at<int>(actor,0x5d);
        frame+=direction;
        if (frame<0) frame=count-1;
        else if (frame>=count) frame=0;
        at<int>(actor,0x1c)=actor[0x50+frame];
        x+=direction*step[direction>0?2:1];
        if (x<0) x=0;
        if (!alternate && x>540) x=540;
        delay=step[0];
        break;
    }
    }
}
extern "C" void __fastcall TickBoardSprites(P self,void *,int timer) {
    if (!timer) {
        if (at<P>(self,0x7bd) && panelTicks::finished(at<int>(self,0x7b9))) {
            invoke(0x49650d,self);
            at<P>(self,0x7bd)=nullptr;
        }
        return;
    }
    if (self[0x1f9]) return;
    if (!--at<int>(self,0x1f5)) invoke(0x492c40,self);
    invoke(0x4935be,self);
    for (P actor=at<P>(self,0x7a5);actor;actor=at<P>(actor,0x69)) stepActor(self,actor);
    invoke(0x493d3e,self);
    invoke(0x494b97,self);
    RefreshBoardSprites(self,nullptr);
}
}
