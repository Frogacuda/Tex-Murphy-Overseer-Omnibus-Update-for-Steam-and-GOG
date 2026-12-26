namespace pointerView {
constexpr int system = 0x81, animated = 0x82;


using raster::Region;
using views::invoke;

static void waitForMotion(P self) {
    while (at<volatile int>(self,0x14) || at<volatile int>(self,0x18)) Sleep(1);
}

// The view borrows the display pixels. Restore its local clip after every
// cursor operation, including positions partially outside the screen.
static void paintPointer(P self, bool restore, bool draw, int x=0, int y=0) {
    P canvas=at<P>(self,0x20), patch=at<P>(self,0x174);
    P manager=puzzle::manager();
    if (!canvas || !invoke<int>(0x4c6110,manager)) return;
    Region clip=at<Region>(canvas,0x20), bounds=at<Region>(canvas,0x30);
    Region full{0,0,raster::state(canvas).width-1,raster::state(canvas).height-1};
    at<Region>(canvas,0x20)=at<Region>(canvas,0x30)=full;
    int dx=at<int>(self,0x48),dy=at<int>(self,0x4c);
    int w=at<int>(self,0x50),h=at<int>(self,0x54);
    auto &saved=at<int>(self,0x180);
    auto &point=at<POINT>(self,0x184);
    bool drawable=patch && at<int>(self,0x5c) && w>0 && h>0;
    if (restore && saved && drawable)
        CopyCanvasRegion(canvas,nullptr,point.x-dx,point.y-dy,patch,{0,0,w-1,h-1});
    saved=0;
    if (draw) {
        point={x,y};
        if (drawable) {
            CopyCanvasRegion(patch,nullptr,0,0,canvas,{x-dx,y-dy,x-dx+w-1,y-dy+h-1});
            saved=1;
            // Save and restore the entire patch across page changes, but
            // never draw past the active page on the cursor's own clone.
            if (P screen=gameView::windows(manager).screen) {
                Region page{0,0,at<int>(screen,8)-1,at<int>(screen,12)-1};
                at<Region>(canvas,0x20)=at<Region>(canvas,0x30)=intersectInclusive(full,page);
            }
            DrawPointerFrame(self+0x38,nullptr,canvas,x,y);
        }
    }
    Region clipped=intersectInclusive(bounds,full);
    at<Region>(canvas,0x30)=clipped;
    at<Region>(canvas,0x20)=intersectInclusive(clip,clipped);
    invoke(0x4c6140,manager);
}

static void restorePatch(P self) {
    waitForMotion(self);
    paintPointer(self,true,false);
}
static void showSprite(P self) {
    waitForMotion(self);
    POINT p=at<POINT>(self,0x184);
    GetPoint(&p);
    paintPointer(self,false,true,p.x,p.y);
}
}

extern "C" void __fastcall UseSystemPointer(P self, void *, HCURSOR handle)
{
    int &changing = at<int>(self, 0x1c);
    int previous = changing;
    changing = 1;
    bool visible = at<int>(self, 0x34) > 0;
    int &kind = at<int>(self, 0x38);
    if (visible && kind == pointerView::system) ShowCursor(FALSE);
    if (visible && kind == pointerView::animated) {
        at<int>(self, 0x10) = 1;
        pointerView::restorePatch(self);
        at<int>(self, 0x180) = 0;
        at<int>(self, 0x10) = 0;
    }
    views::invoke(0x4e2450, self + 0x38, handle);
    kind = pointerView::system;
    SetCursor(handle);
    if (visible) ShowCursor(TRUE);
    if (at<P>(self, 4) && at<int>(self, 0x18c)) {
        pointerView::discard(at<P>(self, 4));
        at<int>(self, 0x18c) = 1;
    }
    changing = previous;
}

extern "C" void __fastcall HidePointerView(P self, void *, int restore)
{
    at<int>(self, 12) = 1;
    int count = --at<int>(self, 0x34);
    if (!*game<int *>(0x5420d4)) { at<int>(self,12)=0; return; }
    if (count == 0) {
        int kind = at<int>(self, 0x38);
        if (kind == pointerView::system) ShowCursor(FALSE);
        if (kind == pointerView::animated) {
            if (restore && at<int>(self, 0x180)) pointerView::restorePatch(self);
            at<int>(self, 0x180) = 0;
        }
    }
    at<int>(self, 12) = 0;
}

namespace pointerView {
extern "C" void __fastcall PositionGamePointer(P self,void *,int x,int y) {
    SetPoint(x,y);
    if (at<int>(self,0x38)==animated && at<int>(self,0x34)>0)
        paintPointer(self,true,true,x,y);
}
extern "C" void __fastcall MoveGamePointer(P self,void *,int x,int y) {
    auto &point=at<POINT>(self,0x184);
    if (at<int>(self,0x38)!=animated || (point.x==x && point.y==y)) return;
    at<volatile int>(self,0x14)=1;
    if (at<int>(self,0x34)>0) paintPointer(self,true,true,x,y);
    point={x,y};
    at<volatile int>(self,0x14)=0;
}
extern "C" void __fastcall ShowGamePointer(P self,void *) {
    at<volatile int>(self,0x10)=1;
    if (++at<int>(self,0x34)==1 && *game<int *>(0x5420d4)) {
        int kind=at<int>(self,0x38);
        if (kind==system) ShowCursor(TRUE);
        if (kind==animated) showSprite(self);
    }
    at<volatile int>(self,0x10)=0;
}

// Only advance the frame here. Pixel writes belong to the presentation thread.
extern "C" void __fastcall AdvanceGamePointer(P self,void *) {
    at<volatile int>(self,0x18)=1;
    if (!at<volatile int>(self,0x1c) && !at<volatile int>(self,0x10) &&
        !at<volatile int>(self,12) && !at<volatile int>(self,0x14) &&
        at<int>(self,0x38)==animated && at<int>(self,0x34)>0) {
        int mode=at<int>(self,0x60), count=at<int>(self,0x40);
        auto &frame=at<int>(self,0x170);
        if ((mode || frame) && --at<int>(self,0x16c)<=0) {
            at<int>(self,0x16c)=at<int>(self,0x58);
            if (++frame>=count) frame=mode==2 && count>1 ? 2-count : 0;
        }
    }
    at<volatile int>(self,0x18)=0;
}

extern "C" void __fastcall ChangeGamePointer(P self,void *,P image) {
    if (!image || !at<int>(image,0) || at<P>(self,0x44)==at<P>(image,12)) return;
    auto &changing=at<volatile int>(self,0x1c);
    int previous=changing;
    changing=1;
    bool visible=at<int>(self,0x34)>0;
    auto &kind=at<int>(self,0x38);
    if (visible) {
        at<volatile int>(self,0x10)=1;
        waitForMotion(self);
        if (kind==system) ShowCursor(FALSE);
        if (kind==animated && at<int>(self,0x180)) {
            paintPointer(self,true,false);
            at<int>(self,0x180)=0;
        }
        at<volatile int>(self,0x10)=0;
    }
    invoke(0x4e24ee,self+0x38,image);
    if (kind==1 || kind==system) {
        kind=system;
        SetCursor(at<HCURSOR>(self,0x3c));
        if (visible) ShowCursor(TRUE);
    } else if (kind==2 || kind==animated) {
        kind=animated;
        auto &patch=at<P>(self,0x174);
        int &w=at<int>(self,0x178), &h=at<int>(self,0x17c);
        if (!patch || at<int>(image,24)>w || at<int>(image,28)>h) {
            if (patch) views::dispatch(patch,0x20,1);
            w=(std::max)(w,at<int>(image,24));
            h=(std::max)(h,at<int>(image,28));
            patch=views::dispatch<P>(gameView::windows().screen,0x1c,w,h);
        }
        if (visible) {
            at<volatile int>(self,0x10)=1;
            showSprite(self);
            at<volatile int>(self,0x10)=0;
        }
    }
    if (at<int>(self,0x18c)) discard(at<P>(self,4));
    changing=previous;
}
}
