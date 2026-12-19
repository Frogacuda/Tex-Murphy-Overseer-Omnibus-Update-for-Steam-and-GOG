static void drawArrowHead(P canvas, int x, int y, int direction = -1)
{
    using views::invoke;
    Pixel point{};
    invoke(gameEntry::drawCanvasPixel, canvas, &point, x, y);
    for (int i = 1; i <= 3; ++i) {
        at<int>(canvas, 0x4c) = x - i;
        at<int>(canvas, 0x50) = y + direction*i;
        invoke(gameEntry::canvasLineTo, canvas, x + i, y + direction*i);
    }
    at<int>(canvas, 0x58) = 1;
    invoke(gameEntry::drawCanvasRectangle, canvas, x - 1, y + (direction>0 ? 4 : -7), x + 1, y + (direction>0 ? 7 : -4));
}

extern "C" void __fastcall LoadVerticalThumb(P self, void *, int resource)
{
    loadScrollThumb(self, resource, true);
}

extern "C" void __fastcall PaintVerticalTrack(P self, void *)
{
    using namespace vscroll;
    auto &s = state(self);
    P track = at<P>(self, 0x88), thumb = at<P>(self, 0x90);
    if (!track || !thumb) return;
    Region box = at<Region>(self, 0x14);
    P canvas = invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), self);
    int height = at<int>(thumb, 12);
    int travel = at<int>(track, 12) - height;
    int start = box.top + abs(at<int>(self, 0xa0) - at<int>(self, 0x98)) + s.inset + 1;
    int range = s.maximum - s.page - s.minimum;
    s.top = range > 0 ? start + int(static_cast<long long>(s.value - s.minimum) * travel / range)
                      : -height / 2;
    s.bottom = s.top + height - 1;
    arrow(self, canvas, Up, 1);
    arrow(self, canvas, Down, 1);
    puzzle::keyArtwork(canvas);
    BlitCanvas(canvas, nullptr, box.left, start, track);
    BlitCanvas(canvas, nullptr, box.left, s.top, thumb);
    invoke(gameEntry::finishWindowPaint, puzzle::manager());
}

static void paintVerticalArrow(P self, P canvas, int released, bool up)
{
    using namespace vscroll;
    Region bounds = at<Region>(self, 0x14);
    if (P art = at<P>(self, up ? 0x84 : 0x8c)) {
        Region source = at<Region>(self, up ? 0x94 : 0xa4);
        if (source.left > source.right) std::swap(source.left, source.right);
        if (source.top > source.bottom) std::swap(source.top, source.bottom);
        if (released) {
            int dx = at<int>(art, 8) - source.width();
            int dy = at<int>(art, 12) - source.height();
            source.left += dx;
            source.right += dx;
            source.top += dy;
            source.bottom += dy;
        }
        puzzle::keyArtwork(canvas);
        CopyCanvasRegion(canvas, nullptr, bounds.left, up ? bounds.top : bounds.bottom - source.height() + 1, art, source);
        return;
    }
    Region button{bounds.left + 1, bounds.bottom - bounds.width() + 2, bounds.right - 1, bounds.bottom - 1};
    if (up) {
        button.top = bounds.top + 1;
        button.bottom = bounds.top + bounds.width() - 2;
    }
    invoke(released ? gameEntry::raiseBorder : gameEntry::lowerBorder, self, canvas, button);
    invoke(gameEntry::selectCanvasRaster, canvas, 0, -1);
    controlPaint::pen(self, canvas, 0x50);
    at<int>(canvas, 0x58) = 1;
    invoke(gameEntry::drawCanvasRectangle, canvas, button.left + 1, button.top + 1, button.right - 1, button.bottom - 1);
    int offset = (bounds.width() - 2) / 2 + !released;
    int x = button.left + offset, y = button.top + offset + (up ? -4 : 3);
    if (self[0x2c] & 8) controlPaint::pen(self, canvas, 0x56);
    else at<unsigned>(canvas, 0x90) = *game<unsigned *>(0x594058);
    drawArrowHead(canvas, x, y, up ? 1 : -1);
}

extern "C" void __fastcall PaintUpArrow(P self, void *, P canvas, int released)
{
    paintVerticalArrow(self,canvas,released,true);
}

extern "C" void __fastcall PaintDownArrow(P self, void *, P canvas, int released)
{
    paintVerticalArrow(self,canvas,released,false);
}

extern "C" void __fastcall PaintVerticalScroll(P self, void *)
{
    using namespace vscroll;
    if (!invoke<int>(gameEntry::isVisible,self)) return;
    if (self[0xe4]) {
        PaintVerticalTrack(self,nullptr);
        return;
    }
    auto &s = state(self);
    Region bounds = at<Region>(self,0x14);
    controlPaint::Paint paint(self);
    P canvas = paint.canvas;
    int width = bounds.width();
    int travel = bounds.height() - 3*width + 2;
    int range = s.maximum - s.page - s.minimum;
    if (travel>2 && range>0) {
        s.top = bounds.top + width - 1 + int(static_cast<long long>(s.value-s.minimum)*travel/range);
        s.bottom = s.top + width - 1;
    } else s.top = s.bottom = -1;
    bool focus = at<P>(puzzle::manager(),8)==self && !(self[0x2c]&8);
    invoke(focus ? gameEntry::raiseBorder : gameEntry::lowerBorder,self,canvas,bounds);
    paintVerticalArrow(self,canvas,1,true);
    paintVerticalArrow(self,canvas,1,false);
    Region track{bounds.left+1,bounds.top+width-1,bounds.right-1,bounds.bottom-width+1};
    controlPaint::pen(self,canvas,0x50);
    at<int>(canvas,0x58) = 1;
    invoke(gameEntry::drawCanvasRectangle,canvas,track);
    if (s.top==-1) return;
    track.top = s.top;
    track.bottom = s.bottom;
    invoke(gameEntry::raiseBorder,self,canvas,track);
    auto &flags = at<unsigned short>(canvas,0x5e);
    flags |= 8;
    invoke(gameEntry::selectCanvasRaster,canvas,(flags>>4)&15,-1);
    if (P thumb = at<P>(self,0x90))
        BlitCanvas(canvas,nullptr,track.left+track.width()/2-at<int>(self,0xb8)/2,
                   track.top+track.height()/2-at<int>(self,0xb4)/2,thumb);
}
