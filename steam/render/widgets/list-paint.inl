namespace listControl {
using raster::Region;
using views::invoke;
using views::dispatch;

Region interior(P self, P canvas)
{
    Region box = at<Region>(self, 0x14), clip;
    if (!state(self).hideScrollBar) box.right -= 2 * *game<int *>(0x55ea98);
    ++box.left;
    ++box.top;
    --box.right;
    --box.bottom;
    clip = intersectInclusive(box, at<Region>(canvas, 0x30));
    at<Region>(canvas, 0x20) = clip;
    return box;
}

}

namespace controlPaint {
using views::dispatch;
using views::invoke;
using raster::Region;
using controlPaint::pen;

void enableTransparency(P canvas)
{
    auto &flags = raster::state(canvas).flags;
    flags |= 8;
    invoke(gameEntry::selectCanvasRaster, canvas, (flags >> 4) & 15, -1);
}

}

extern "C" void __fastcall PaintListRow(P self, void *, P canvas, int index, int top)
{
    using namespace listControl;
    using namespace controlPaint;
    if (!invoke<int>(0x4e57cb, self, index)) return;
    P item = invoke<P>(0x4e3bef, self, index);
    if (!item) return;
    auto &s = state(self);
    Region row = interior(self, canvas);
    row.top += s.rowHeight * (index - (top < 0 ? s.top : top));
    row.bottom = row.top + s.rowHeight - 1;
    unsigned style = at<unsigned>(self, 0x2c);
    bool selected = !(style & 0x4000) &&
        ((style & 0x40000000) ? (item[4] & 1) : s.selection == index);
    bool focus = gameView::windows().focus == self;
    if (style & 0x200) {
        int flags = (style & 8 ? 4 : 0) | (selected ? (focus ? 17 : 1) : 0);
        DrawItem draw{self, canvas, row, 0x83, at<int>(self, 0x24), index, flags, at<unsigned>(item, 0)};
        dispatch(at<P>(self, 0x30), 0x80, &draw);
        return;
    }
    invoke(gameEntry::selectCanvasRaster, canvas, 0, -1);
    raster::state(canvas).filled = 1;
    if (style & 8) pen(self, canvas, 0x6e);
    pen(self, canvas, selected ? 0x71 : 0x50);
    invoke(gameEntry::drawCanvasRectangle, canvas, row);
    enableTransparency(canvas);
    raster::state(canvas).penX = row.left + 1;
    raster::state(canvas).penY = row.top + 1;
    if (style & 8) pen(self, canvas, 0x6b);
    pen(self, canvas, selected ? (focus ? 0x65 : 0x74) : 0x5c);
    // The tab separates the visible label from the stored value.
    char *label = reinterpret_cast<char *>(item + 8);
    char *tab = strchr(label, 9);
    if (tab) *tab = 0;
    invoke(gameEntry::drawText, canvas, label, 0);
    if (tab) *tab = 9;
}

extern "C" void __fastcall UpdateListRows(P self, void *, int oldSelection, int oldTop)
{
    using namespace listControl;
    using namespace controlPaint;
    if (!gameUI::isVisible(self)) return;
    controlPaint::Paint paint(self);
    P canvas = paint.canvas;
    Region area = interior(self, canvas);
    enableTransparency(canvas);
    raster::state(canvas).filled = 1;
    auto &s = state(self);
    bool changed = oldSelection != s.selection;
    if (changed && oldSelection >= 0) PaintListRow(self, nullptr, canvas, oldSelection, oldTop);
    if (oldTop >= 0 && oldTop != s.top) {
        int dy = s.rowHeight;
        if (s.noCopyScroll || abs(oldTop - s.top) != 1 || dy >= area.height()) {
            dispatch(self, 0xb4);
            return;
        }
        bool forward = oldTop < s.top;
        dispatch(canvas, 0x3c, area.left, area.top + (forward ? dy : 0),
                 area.left, area.top + (forward ? 0 : dy), area.width(), area.height() - dy);
        PaintListRow(self, nullptr, canvas, forward ? s.top + s.visible - 1 : s.top, -1);
        area.top += s.visible * dy;
        if (forward && area.top <= area.bottom) {
            pen(self, canvas, 0x50);
            invoke(gameEntry::drawCanvasRectangle, canvas, area);
        }
    }
    if (changed) PaintListRow(self, nullptr, canvas, s.selection, -1);
}

extern "C" void __fastcall PaintListControl(P self, void *)
{
    using namespace listControl;
    using namespace controlPaint;
    if (!gameUI::isVisible(self)) return;
    auto &s = state(self);
    Region box = at<Region>(self,0x14);
    if (!s.hideScrollBar) {
        box.right -= 2 * *game<int *>(0x55ea98);
        dispatch(s.scrollBar,0xb4);
    }
    controlPaint::Paint paint(self);
    P canvas = paint.canvas;
    invoke(gameView::windows().focus==self ? gameEntry::raiseBorder : gameEntry::lowerBorder,self,canvas,box);
    Region rest = interior(self,canvas);
    enableTransparency(canvas);
    raster::state(canvas).filled = 1;
    for (int i=s.top;i<s.count && i<=s.top+s.visible;++i) {
        PaintListRow(self,nullptr,canvas,i,-1);
        rest.top += s.rowHeight;
    }
    if (rest.top<rest.bottom) {
        pen(self,canvas,0x50);
        invoke(gameEntry::drawCanvasRectangle,canvas,rest);
    }
}

extern "C" void __fastcall AppendWrappedRows(P self, void *, const char *text, unsigned value)
{
    using views::invoke;
    P list = at<P>(self,0);
    if (!list || !text) return;
    int width = invoke<int>(0x4e5b1b,list)-2 * *game<int *>(0x55ea98);
    P font = raster::state(gameView::windows().screen).smoothFont;
    while (*text) {
        char row[256]{};
        unsigned used = 0, split = 0;
        const char *resume = nullptr;
        while (*text && used<255) {
            char ch = *text;
            if (ch=='\r' || ch=='\n') {
                ++text;
                if (*text==(ch=='\n'?'\r':'\n')) ++text;
                break;
            }
            unsigned n = ch=='\t' ? 5 : 1;
            if (used+n>255) break;
            memset(row+used,ch=='\t'?' ':ch,n);
            if (invoke<int>(gameEntry::smoothTextWidth,font,row)>width && used) {
                if (ch==' ') {
                    while (*text==' ') ++text;
                } else if (resume) {
                    text = resume;
                    used = split;
                }
                break;
            }
            used += n;
            ++text;
            if (ch==' ' || ch=='\t') {
                split = used;
                resume = text;
            }
        }
        row[used] = 0;
        invoke(gameEntry::addListRow,list,row,value);
    }
}
