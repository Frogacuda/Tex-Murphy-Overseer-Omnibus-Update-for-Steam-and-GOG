// The 800x600 profile wraps DVD text to 580 pixels at x=80,
// with up to four rows starting at y=500..545. Let the game paint
// those glyphs on black, then restore the underlying interactive UI.
struct SubtitleLayer
{
    std::vector<Pixel> saved, ink;
    void clear() { ink.clear(); }

    template<class Row, class Draw>
    void paint(Row row, Draw draw, int left=50, int top=490, int width=640, int height=80)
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
// Positions come from the caption window, including the notebook and
// puzzle layouts. Only bottom-docked lines use the larger DVD type scale.
struct VoiceLayer : SubtitleLayer
{
    P owner = nullptr;
    int x = 0, y = 0, width = 0, height = 0;
    VoicePlane layout{};
    bool begin(P window, int w, int h, bool puzzle, bool examine)
    {
        clear();
        int l=at<int>(window,0x14), t=at<int>(window,0x18);
        int r=at<int>(window,0x1c), b=at<int>(window,0x20);
        if (l<0 || t<0 || l>=w || t>=h || r<=l || b<=t) {
            owner=nullptr;
            return false;
        }
        int cols=std::min(w-1,r)-l+1, rows=std::min(h-1,b)-t+1;
        // RefreshSpeech can repaint during the handoff to another view.
        if (owner==window && x==l && y==t && width==cols && height==rows)
            return true;
        owner=window;
        x=l; y=t; width=cols; height=rows;
        bool docked=b>=h-1 && width<=600 && h>=570 && w>=690;
        layout={nullptr,x,y,docked?640:width,docked?80:height,unsigned(w),unsigned(h),docked};
        if (!docked && (puzzle || examine) && w>=640 && h>=480) {
            layout.sourceW=640;
            layout.sourceH=480;
            if (!puzzle) {
                layout.x-=(w-640)/2;
                layout.y-=(h-480)/2;
            }
        }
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
        penX=80;
        penY=500+std::clamp(index,0,3)*15;
        paint(row,draw);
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
