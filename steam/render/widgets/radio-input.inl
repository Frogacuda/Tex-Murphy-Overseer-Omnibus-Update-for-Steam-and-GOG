namespace radioInput {
bool isRadio(P candidate)
{
    return candidate && views::dispatch<int>(candidate, 0x98) == 16;
}

P neighbor(P self, bool forward)
{
    if (!forward && (self[0x2c] & 0x20)) return nullptr;
    P other = at<P>(self, forward ? 0x3c : 0x40);
    if (!isRadio(other) || (forward && (other[0x2c] & 0x20))) return nullptr;
    return other;
}
}

extern "C" P __fastcall InitRadio(P self, void *, P label, int x, int y, P parent, int id, unsigned flags)
{
    P canvas = at<P>(puzzle::manager(), 0x1c);
    int height = *game<int *>(0x55ea9c);
    int width = views::invoke<int>(0x4b443b, at<P>(canvas, 0x68), label) + height / 2 + height;
    at<raster::Region>(self, 0x14) = {};
    at<P>(self, 0) = game<P>(0x52a000);
    at<P>(self, 12) = nullptr;
    views::invoke(0x4bedc8, self, label, x, y, width, height + 3, parent, id, flags);
    at<P>(self, 0) = game<P>(0x52e6e8);
    at<int>(self, 0x84) = at<int>(self, 0x88) = at<int>(self, 0x8c) = 0;
    views::invoke(gameEntry::setRestore, self);
    at<P>(self, 0x90) = views::invoke<P>(0x4c82a7, puzzle::manager());
    return self;
}

extern "C" void __fastcall ReleaseRadio(P self, void *, int x, int y)
{
    using views::invoke;
    if (!at<int>(self, 0x88) || !invoke<int>(gameEntry::isVisible, self) || (self[0x2c] & 8)) return;
    views::dispatch(self, 0x5c, x, y);
    at<int>(self, 0x88) = 0;
    invoke(gameEntry::dropCapture, self);
    if (!at<int>(self, 0x8c)) {
        invoke(0x4d61fe, self);
        return;
    }
    P first = self;
    while (P previous = radioInput::neighbor(first, false)) first = previous;
    for (P item = first; item; item = radioInput::neighbor(item, true)) {
        if (item == self || !invoke<int>(0x4d61df, item)) continue;
        invoke(0x4d619c, item, 0);
        views::dispatch(at<P>(self, 0x30), 0x18, item, 301);
    }
    at<int>(self, 0x84) = 1;
    invoke(0x4d61fe, self);
    views::dispatch(at<P>(self, 0x30), 0x18, self, 300);
}

extern "C" void __fastcall RadioKey(P self, void *, int key)
{
    switch (key & 255) {
    case VK_SPACE:
        views::dispatch(self, 0x38, at<int>(self, 0x14), at<int>(self, 0x18));
        views::dispatch(self, 0x3c, at<int>(self, 0x14), at<int>(self, 0x18));
        break;
    case VK_LEFT: case VK_UP: case VK_RIGHT: case VK_DOWN: {
        P next = radioInput::neighbor(self, (key & 255) >= VK_RIGHT);
        if (next && !(next[0x2c] & 8)) views::dispatch(next, 0xac);
        break;
    }
    default:
        views::dispatch(at<P>(self, 0x30), 0x28, key);
    }
}

namespace controlPaint { void position(P, int, int); }

extern "C" void __fastcall DrawRadioControl(P self, void *)
{
    using namespace controlPaint;
    using views::invoke;
    if (!invoke<int>(gameEntry::isVisible,self)) return;
    bool focus=at<P>(puzzle::manager(),8)==self;
    bool disabled=(self[0x2c]&8)!=0;
    Region box=at<Region>(self,0x14);
    if (self[0x2d]&2) {
        DrawItem item{self,nullptr,box,0x87,at<int>(self,0x24),0,(disabled?4:0)|(focus?16:0),0};
        views::dispatch(at<P>(self,0x30),0x80,&item);
        return;
    }
    Paint paint(self);
    P canvas=paint.canvas;
    if (!canvas) return;
    if (at<P>(self,16) && at<P>(self,12) && at<P>(self,8))
        BlitCanvas(canvas,nullptr,box.left,box.top,at<P>(self,16));
    P font=at<P>(canvas,0x68);
    if (!font || !at<P>(font,0)) return;
    int size=at<P>(font,0)[9]-1;
    if (size<=0) return;
    bool pressed=at<int>(self,0x88) && at<int>(self,0x8c);
    bool active=focus && !disabled;
    int checked=at<int>(self,0x84);
    int pad=*game<int *>(0x55ea9c);
    if (P art=at<P>(self,0x90)) {
        int frame=checked|(pressed?2:0)|(active?4:0);
        int h=at<int>(art,12), dx=(std::max)(0,(box.bottom-box.top-h)/2);
        at<Pixel>(canvas,0xd4)=actionIcons::rgb(canvas,255,0,255);
        canvas[0x5e]|=8;
        SelectCanvasRaster(canvas,nullptr,canvas[0x5e]>>4,-1);
        CopyCanvasRegion(canvas,nullptr,box.left+dx,box.top+dx,art,{frame*h,0,(frame+1)*h-1,h-1});
    } else {
        SelectCanvasRaster(canvas,nullptr,0,-1);
        int radius=size/2, cx=box.left+radius;
        auto line=[&](int x,int y){ CanvasLineTo(canvas,nullptr,x,y); };
        auto diamond=[&](int r,int top,bool solid) {
            for (int n=0;n<=2*r;++n) {
                float mix=0.4f*n/size;
                float factor=pressed?1.f-mix:.6f+mix;
                if (solid) actionIcons::rgb(canvas,1,1,1);
                else actionIcons::rgb(canvas,int(self[0x52]*factor),int(self[0x51]*factor),int(self[0x50]*factor));
                position(canvas,cx+n/2,top+(n+1)/2);
                line(cx-r+(n+1)/2,top+r+n/2);
            }
        };
        diamond(radius,box.top,false);
        if (checked) diamond((size-pad/2)/2,box.top+pad/4,true);
        if (focus) {
            at<Pixel>(canvas,0x90)=*game<Pixel *>(0x594058);
            position(canvas,cx,box.top);
            line(box.left,box.top+radius);
            line(cx,box.top+2*radius);
            line(cx+radius,box.top+radius);
            line(cx,box.top);
        }
    }
    P text=at<P>(self,0x28);
    if (!text || !*text) return;
    canvas[0x5e]&=0xf7;
    SelectCanvasRaster(canvas,nullptr,canvas[0x5e]>>4,-1);
    auto caption=[&](int offset,int shift) {
        pen(self,canvas,offset);
        position(canvas,box.left+size+pad/4+shift,box.top+2+shift);
        invoke(gameEntry::drawText,canvas,text,1);
    };
    if (invoke<int>(0x4c82c6,puzzle::manager(),1)) caption(0x62,1);
    caption(active?0x7d:disabled?0x6b:0x59,0);
}
