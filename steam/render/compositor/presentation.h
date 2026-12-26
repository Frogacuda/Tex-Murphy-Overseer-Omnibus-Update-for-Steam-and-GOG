#pragma once
#include <algorithm>
#include <cmath>

namespace native {
struct Rect { float x, y, w, h; };

inline Rect fit(unsigned w, unsigned h, unsigned uiW, unsigned uiH)
{
    float s = std::min(float(w) / uiW, float(h) / uiH);
    return {(w - uiW * s) * .5f, (h - uiH * s) * .5f, uiW * s, uiH * s};
}

// Coordinates are authored independently of allocation pitch and output size.
// WinMan paints puzzle boards at the origin and inspection art in the center.
struct ViewSpace {
    int x, y;
    unsigned w, h;
    static constexpr ViewSpace original() { return {0,0,640,480}; }
    static constexpr ViewSpace adaptive(unsigned w, unsigned h) { return {0,0,w,h}; }
    static constexpr ViewSpace centered(unsigned w, unsigned h) {
        auto art = original();
        if (w < art.w || h < art.h) return adaptive(w,h);
        art.x = int((w-art.w)/2);
        art.y = int((h-art.h)/2);
        return art;
    }
    int centerX(int width) const { return x+(int(w)-width)/2; }
    Rect source() const { return {float(x),float(y),float(w),float(h)}; }
};

struct CaptionStrip {
    static constexpr int width=ViewSpace::original().w, height=80;

    // Scale with picture height. On a 4:3 display the lower matte of a
    // 16:9 picture holds exactly one strip. Wider displays use whatever
    // matte remains, then keep the strip inside the picture's lower edge.
    static Rect movie(Rect picture, float targetHeight, bool fullFrame) {
        const float w=picture.w*(fullFrame ? 1.f : .75f);
        const float h=picture.h*height/ViewSpace::original().h;
        return {picture.x+(picture.w-w)*.5f,std::min(targetHeight-h,picture.y+picture.h),w,h};
    }
};

// Inventory captions share the artwork's origin, including on a puzzle board.
// Pixel extents here are counts. Window::placePanel takes coordinate deltas.
struct CaptionBox {
    int x, y, width, height;
    static CaptionBox inspection(ViewSpace art, int pixels, int rows, int lineHeight) {
        const int width=std::clamp(pixels+20,20,int(art.w));
        const int height=std::min(int(art.h)-10,rows*std::max(20,lineHeight)+20);
        return {art.centerX(width),art.y+int(art.h)-10-height,width,height};
    }
};

enum class Page { Interface, Board, Inspection };
inline ViewSpace content(Page page, unsigned w, unsigned h)
{
    if (page == Page::Board) return ViewSpace::original();
    if (page == Page::Inspection) return ViewSpace::centered(w,h);
    return ViewSpace::adaptive(w,h);
}

// Both input and rendering fit the same view to the client. A lower resolution
// render target receives the client rectangle scaled into its own pixels.
struct Projection {
    ViewSpace view;
    Rect area;

    Rect project(Rect r) const {
        const float sx=area.w/view.w, sy=area.h/view.h;
        return {area.x+(r.x-view.x)*sx,area.y+(r.y-view.y)*sy,r.w*sx,r.h*sy};
    }
    bool place(float x, float y, Rect &source, Rect &dest) const {
        float left=std::max(float(view.x),x), top=std::max(float(view.y),y);
        float right=std::min(view.x+float(view.w),x+source.w);
        float bottom=std::min(view.y+float(view.h),y+source.h);
        if (right<=left || bottom<=top) return false;
        source={source.x+left-x,source.y+top-y,right-left,bottom-top};
        dest=project({left,top,source.w,source.h});
        return true;
    }
    struct Axis {
        int offset, count;
        float origin, span;
        int logical(int pixel) const {
            return offset+std::clamp(int((double(pixel)+.5-origin)*count/span),0,count-1);
        }
        int edge(int cell) const {
            return int(std::ceil(double(origin)+double(cell-offset)*span/count-.5));
        }
        struct Range { int first, end; };
        Range constrain(int first, int end) const {
            first=std::clamp(first,offset,offset+count-1);
            return {first,std::clamp(end,first+1,offset+count)};
        }
        Range capture(int first, int end, int limit) const {
            int start=std::clamp(physical(first,first),0,limit-1);
            return {start,std::clamp(edge(end),start+1,limit)};
        }
        int physical(int cell, int first) const {
            // A downscaled one-cell lock can fall between physical pixels.
            int pos=edge(cell);
            return cell==first && pos==edge(cell+1) ? pos-1 : pos;
        }
    };
    Axis horizontal() const { return {view.x,int(view.w),area.x,area.w}; }
    Axis vertical() const { return {view.y,int(view.h),area.y,area.h}; }
};

struct ViewportFit {
    unsigned clientW, clientH;
    Projection client(ViewSpace v) const { return {v,fit(clientW,clientH,v.w,v.h)}; }
    Projection target(ViewSpace v,unsigned w,unsigned h) const {
        auto p=client(v);
        if (clientW!=w || clientH!=h) {
            auto &r=p.area;
            r={r.x*w/clientW,r.y*h/clientH,r.w*w/clientW,r.h*h/clientH};
        }
        return p;
    }
};
}
