// Capture glyphs on black, then restore the underlying interactive UI.
struct SubtitleLayer
{
    std::vector<Pixel> saved, ink;
    void clear() { ink.clear(); }

    // Same 580-pixel wrap and baseline spacing as the DVD caption table,
    // expressed inside the 640x80 strip. The canvas is only scratch space.
    template<class Row, class Draw>
    void movieLine(int w, int h, int count, int index, Row row, Draw draw)
    {
        constexpr int baseline[4][4]={{30},{20,40},{10,30,50},{10,25,40,55}};
        constexpr int width=native::CaptionStrip::width, height=native::CaptionStrip::height;
        if (w<width || h<height || count<1 || count>4 || index<0 || index>=count) return;
        int left=(w-width)/2, top=h-height;
        paint(row,[&]{ draw(left+30,top+baseline[count-1][index]); },left,top,width,height);
    }

    template<class Row, class Draw>
    void paint(Row row, Draw draw, int left, int top, int width, int height)
    {
        saved.resize(width * height);
        ink.resize(width * height);
        std::vector<Pixel *> lines(height);
        for (int y = 0; y < height; ++y)
        {
            auto p = lines[y] = row(top + y) + left;
            std::copy_n(p, width, saved.data() + y * width);
            std::fill_n(p, width, 0u);
        }
        draw();
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                auto c = lines[y][x];
                if (!(c & 0xffffff)) continue;
                int i = y * width + x;
                ink[i] = rgba(c, false);
                auto edge = [&](int j) { if (!ink[j]) ink[j] = 0xb0000000u; };
                if (x) edge(i - 1);
                if (x + 1 < width) edge(i + 1);
                if (y) edge(i - width);
                if (y + 1 < height) edge(i + width);
            }
            std::copy_n(saved.data() + y * width, width, lines[y]);
        }
    }
};
// Window mode byte. Examinations used to borrow chapter mode while the
// inventory held the window. Give them a distinct value until restore.
enum class CaptionMode : unsigned char { room=0, chapter=1, puzzle=3, videoMenu=5, inspection=6, authored=255 };
inline CaptionMode &captionMode(P window) { return at<CaptionMode>(window,0x127); }

// Positions come from the caption window, including the notebook and
// puzzle layouts. Only bottom-docked lines use the larger DVD type scale.
struct VoiceLayer : SubtitleLayer
{
    P owner = nullptr;
    int x = 0, y = 0, width = 0, height = 0;
    VoicePlane layout{};
    int left=0, top=0, right=0, bottom=0;
    CaptionMode mode=CaptionMode::authored;
    bool begin(P window, int w, int h, native::ViewSpace space, CaptionMode next=CaptionMode::authored)
    {
        clear();
        int l=at<int>(window,0x14), t=at<int>(window,0x18);
        int r=at<int>(window,0x1c), b=at<int>(window,0x20);
        if (l<0 || t<0 || r<=l || b<=t || !space.w || !space.h) {
            owner=nullptr;
            return false;
        }
        // Room speech belongs to a persistent window created before a
        // puzzle opens. Anchor the paragraph in the view where it starts.
        // A refresh must retain that projection even after a page change.
        if (owner!=window || mode!=next || left!=l || top!=t || right!=r || bottom!=b) {
            mode=next;
            left=l; top=t; right=r; bottom=b;
            width=std::min(int(space.w),r-l+1);
            height=std::min(int(space.h),b-t+1);
            int px=mode==CaptionMode::room ? space.centerX(width) :
                std::clamp(l,space.x,space.x+int(space.w)-width);
            int py=std::clamp(t,space.y,space.y+int(space.h)-height);
            bool docked=mode==CaptionMode::chapter;
            layout={nullptr,px,py,docked?native::CaptionStrip::width:width,docked?native::CaptionStrip::height:height,space,docked};
        }
        // Only the temporary glyph capture has to fit today's canvas.
        // Never truncate the right half of a paragraph to make it fit.
        if (layout.w>w || layout.h>h || width<=16) {
            owner=nullptr;
            return false;
        }
        owner=window;
        x=std::clamp(layout.x,0,w-layout.w);
        y=std::clamp(layout.y,0,h-layout.h);
        return true;
    }
    bool remove(P window)
    {
        if (owner != window) return false;
        owner=nullptr;
        clear();
        return true;
    }
    template<class Row, class Draw>
    void line(Row row, Draw draw, int &penX, int &penY)
    {
        if (!layout.docked)
            return paint(row, draw, x, y, width, height);
        int oldX=penX, oldY=penY;
        int index=(oldY-y-6)/20;
        penX=x+30;
        penY=y+10+std::clamp(index,0,3)*15;
        paint(row,draw,x,y,layout.w,layout.h);
        penX=oldX;
        penY=oldY;
    }
    VoicePlane plane() const
    {
        if (!owner || ink.empty()) return {};
        auto result=layout;
        result.pixels=ink.data();
        return result;
    }
};
