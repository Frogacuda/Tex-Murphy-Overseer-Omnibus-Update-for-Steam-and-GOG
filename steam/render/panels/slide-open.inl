#include "slide-clock.h"
namespace panes {
// Slide and repaint use the same native-size slice. The monitor-sized
// transform is applied once by the compositor, never by the panel.
static void paintSlice(P self, P image, int extent, const controlPaint::MovingArt *motion = nullptr, P background = nullptr)
{
    using raster::Region;
    Region screen = at<Region>(at<P>(puzzle::manager(), 4), 0x14);
    Region open = at<Region>(self, 0xd0);
    int w = at<int>(image, 8), h = at<int>(image, 12);
    unsigned edge = self[0x8c];
    extent = std::min(extent, (edge & 3) ? w : h);
    if (extent <= 0 && !background) return;
    Region src{0, 0, w - 1, h - 1};
    int x = open.left, y = open.top;
    if (edge & 1) {
        x = screen.right + 1 - extent;
        src.right = extent - 1;
    } else if (edge & 2) {
        x = screen.left;
        src.left = w - extent;
    } else if (edge & 4) {
        y = screen.top;
        src.top = h - extent;
    } else {
        y = screen.bottom + 1 - extent;
        src.bottom = extent - 1;
    }
    controlPaint::Paint paint(self);
    game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(paint.canvas);
    if (background) {
        CopyCanvasRegion(paint.canvas, nullptr, open.left, open.top, background,
                         {0, 0, open.right-open.left, open.bottom-open.top});
        if (extent <= 0) return;
    }
    if (motion && motion->show(paint.canvas, x, y, src)) return;
    CopyCanvasRegion(paint.canvas, nullptr, x, y, image, src);
}

static void slide(P self, P image, bool closing, P background) {
    P base = at<P>(self,0x84);
    if (!image || !base) return;
    int dim = (self[0x8c]&3) ? 8 : 12;
    int steps = at<int>(self,0xe0);
    if (closing) steps = steps/2+1;
    int edge = at<int>(self,0x94) ? at<int>(self,0x9c) : 0;
    SlideClock travel{at<int>(base,dim),edge,std::max(1,steps),closing};
    auto duration = travel.duration();
    if (steps > 1 && duration > 0) {
        controlPaint::MovingArt motion(image,true);
        using Clock = GameplayPacer;
        Clock::Tick interval = display && display->pacer.period ? display->pacer.period : 10000000;
        auto start = Clock::now();
        DWORD origin = PanelClock();
        int previous = -1;
        for (Clock::Tick elapsed = 0; elapsed < duration;) {
            auto deadline = std::min<Clock::Tick>(duration,(elapsed/interval+1)*interval);
            PanelWait(origin + DWORD((deadline+999999)/1000000));
            elapsed = std::max(deadline,Clock::now()-start);
            if (elapsed >= duration) break;
            int size = travel.extent(elapsed);
            if (!travel.finished(size) && size != previous && size > edge) {
                paintSlice(self,image,size,&motion,background);
                previous = size;
            }
        }
    }
    // Only the settled frame belongs in later window snapshots.
    paintSlice(self,image,closing ? edge : at<int>(image,dim),nullptr,background);
}
}

extern "C" void __fastcall SlidePaneOpen(P self, void *, int animate)
{
    using views::invoke;
    using raster::Region;
    panes::move(self, 0xd0);
    auto open = at<Region>(self, 0xd0);
    P &background = at<P>(self, 0x10);
    if (!at<int>(self, 4) && !background && at<int>(self, 12)) {
        controlPaint::Paint paint(nullptr);
        background = invoke<P>(gameEntry::extractCanvasRegion, paint.canvas, open);
    }
    P image = at<P>(self, 0x88);
    if (!image) return;
    unsigned edge = self[0x8c];
    int length = at<int>(image, (edge & 3) ? 8 : 12);
    int steps = at<int>(self, 0xe0);
    if (animate && steps > 0) panes::slide(self,image,false,nullptr);
    else panes::paintSlice(self,image,length);
    at<int>(self, 4) = at<int>(self, 8) = 1;
}
