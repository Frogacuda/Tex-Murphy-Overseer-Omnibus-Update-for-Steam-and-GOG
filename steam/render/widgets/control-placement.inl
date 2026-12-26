extern "C" int __fastcall EntryPositionAt(P self, void *, int x)
{
    P text = views::dispatch<P>(self, 0xcc);
    P font = raster::state(gameView::windows().screen).smoothFont;
    int limit = at<int>(self, 0x98);
    int pos = 0, left = 0;
    while (text && pos < limit && text[pos]) {
        int width = views::invoke<int>(0x4b434c, font, text[pos], text[pos+1]);
        if (x-left < width/2) break;
        ++pos;
        left += width;
        if (left >= x) break;
    }
    return pos;
}

extern "C" void __fastcall SnapAreaToAnchor(P self, void *, P area)
{
    int count = at<int>(self, 0x53c);
    if (count <= 0 || count > 256) return;
    int x, y;
    views::invoke(0x4356b8, self, area, &x, &y);
    int best = INT_MAX;
    for (int i = 0; i < count; ++i) {
        int ax = at<short>(self, 0x13c + 4*i);
        int ay = at<short>(self, 0x13e + 4*i);
        int dx = abs(ax-x), dy = abs(ay-y);
        int distance = dx > dy ? dx+dy/4 : dy+dx/4;
        if (distance < best) {
            best = distance;
            at<int>(area, 0x18) = ax;
            at<int>(area, 0x1c) = ay;
            area[0x20] = static_cast<unsigned char>(i);
        }
    }
}

extern "C" void __fastcall PlaceChoiceList(P self, void *)
{
    if (!((gameAbi::slot(gameSlot::settings))[0x1d4] & 1)) {
        int x = at<int>(self, 0x14);
        if (!at<int>(self, 0x2ae)) {
            views::dispatch(self, 0xbc, x, at<int>(self, 0x2aa));
        } else {
            int height = at<int>(self, 0x28e)*at<int>(self, 0x296) + 2* *game<int *>(0x53b888)-1;
            int limit = raster::state(gameView::windows().screen).height == 480 ? 420 : 500;
            if (at<int>(self, 0x18)+height >= limit)
                views::dispatch(self, 0xbc, x, limit-height-4);
        }
    }
    views::dispatch(self, 0xd0);
}

extern "C" void __fastcall ClearPanelMark(P self, void *, int row)
{
    controlPaint::Paint paint(nullptr);
    P canvas = paint.canvas;
    int x = at<int>(self, 0x14)+34;
    int y = at<int>(self, 0x18)+144+row*24;
    raster::state(canvas).filled = 1;
    Pixel result{};
    views::dispatch<Pixel *>(canvas, 0x28, &result, 0, 0, 0);
    views::invoke(gameEntry::drawCanvasRectangle, canvas, x, y, x+18, y+18);
}

extern "C" void __fastcall RecolorControlImage(P self, void *, P bgr)
{
    P canvas = at<P>(self, 0x84);
    if (!canvas) return;
    Pixel pixel{};
    views::dispatch<Pixel *>(canvas, 0x28, &pixel, int(bgr[2]), int(bgr[1]), int(bgr[0]));
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    auto read = [&](int x, int y) {
        unsigned value = 0;
        return *views::invoke<unsigned *>(0x4a4a2f, canvas, &value, x, y) & 0xffffff;
    };
    // Each bitmap carries its own background sample. Ignore the storage byte.
    unsigned key = read(2, 2);
    for (int y = 0; y < raster::state(canvas).height; ++y)
        for (int x = 0; x < raster::state(canvas).width; ++x)
            if (read(x, y) == key) views::invoke(gameEntry::drawCanvasPixel, canvas, &pixel, x, y);
}

extern "C" void __fastcall FocusChildAtPoint(P self, void *, int x, int y)
{
    auto contains = [=](P item) {
        const auto &r = at<raster::Region>(item, 0x14);
        return x >= r.left && x <= r.right && y >= r.top && y <= r.bottom;
    };
    P focused = gameView::windows().focus;
    if (focused && focused != self && contains(focused)) return;
    P child = at<P>(self, 0x34);
    while (child && !contains(child)) child = at<P>(child, 0x3c);
    views::dispatch(child ? child : self, 0xac);
}

extern "C" void __fastcall TracePuzzleOutline(P self, void *, P canvas, int x, int y, int index)
{
    P data = self+0x120b;
    if (index < 0 || index >= at<short>(data, 0)) return;
    P point = data + at<short>(data, 2+2*index);
    int startX = x+point[0], startY = y+point[1];
    raster::state(canvas).penX = startX;
    raster::state(canvas).penY = startY;
    Pixel pen{};
    views::dispatch<Pixel *>(canvas, 0x28, &pen, 190, 120, 11);
    for (point += 2; *point != 255; point += 2) {
        views::invoke(gameEntry::canvasLineTo, canvas, x+point[0], y+point[1]);
        raster::state(canvas).penX = x+point[0];
        raster::state(canvas).penY = y+point[1];
    }
    views::invoke(gameEntry::canvasLineTo, canvas, startX, startY);
}

extern "C" void __fastcall DrawPuzzleLetters(P self, void *)
{
    controlPaint::Paint paint(nullptr);
    P canvas = paint.canvas, panel = at<P>(self, 0x514);
    if (!canvas || !panel) return;
    Pixel oldKey = raster::state(canvas).key;
    raster::state(canvas).key = actionIcons::rgb(canvas, 0, 0, 0);
    canvas[0x5e] |= 8;
    SelectCanvasRaster(canvas, nullptr, canvas[0x5e] >> 4, -1);
    raster::state(canvas).font = at<P>(self, 0x196);
    int x = at<int>(panel,0x14)+at<int>(self,0x508);
    int y = at<int>(panel,0x18)+at<int>(self,0x50c);
    for (int i=0; i<at<int>(self,0x4fc); ++i) {
        unsigned char letter[] = {self[0x4df+i],0};
        Pixel pen{};
        views::dispatch<Pixel *>(canvas,0x2c,&pen,0x00c000);
        views::invoke(gameEntry::copyBitmapText,canvas,x+i*at<int>(self,0x510),y,letter);
    }
    raster::state(canvas).key = oldKey;
}

extern "C" void __fastcall RestoreSliderTrack(P self, void *, P canvas)
{
    int x = *game<int *>(0x564820), y = *game<int *>(0x564818)+at<int>(self,0x11c);
    int x2 = x+*game<int *>(0x564824), y2 = y+*game<int *>(0x564828);
    if (x2 < x) std::swap(x,x2);
    if (y2 < y) std::swap(y,y2);
    raster::Region region{x,y,x2,y2};
    P background = at<P>(self,0x84);
    int mode = at<int>(self,0x90);
    if (canvas && (mode == 5 || mode == 6 || at<int>(self,0x94))) {
        SelectCanvasRaster(canvas,nullptr,0,-1);
        views::invoke(gameEntry::copyCanvasRegion,canvas,at<int>(self,0x134),at<int>(self,0x138),background,region);
    }
    views::invoke(gameEntry::copyCanvasRegion,at<P>(self,0x88),x,y,background,region);
}

extern "C" void __fastcall PaintPanelAnswer(P self, void *, int *index, int *row)
{
    using views::invoke;
    if (unsigned(*row) >= 12 || *index < 0 || *index >= at<int>(self,0x21d)) return;
    if (P item = gameUI::dialogItem(self,*row+2201))
        views::dispatch(item,0xd4);
    int id = at<int *>(self,0x221)[*index]+13000;
    P text = invoke<P>(gameEntry::lookupGameString,gameAbi::slot(gameSlot::resources),id);
    controlPaint::Paint paint(nullptr);
    P canvas = paint.canvas;
    using Wrap = P(__cdecl *)(P,int,int,char *,int *,P,int);
    while (canvas && text && *text) {
        char line[1024]{};
        int width;
        P next = game<Wrap>(gameEntry::wrapMovieCaption)(text,515,0,line,&width,at<P>(self,0x109),1);
        raster::state(canvas).penX = at<int>(self,0x14)+78;
        raster::state(canvas).penY = at<int>(self,0x18)+144+24*(*row)++;
        actionIcons::rgb(canvas,255,0,0);
        invoke(gameEntry::drawText,canvas,line,0);
        if (next == text) break;
        text = next;
    }
    ++*index;
}

extern "C" void __fastcall ConfigureScrollRange(P self, void *, int first, int last, int page)
{
    int &low = at<int>(self,0xc0), &end = at<int>(self,0xc4);
    int &position = at<int>(self,0xc8), &visible = at<int>(self,0xd8);
    int oldLow = low, oldEnd = end, oldPosition = position, oldPage = visible;
    low = std::min(first,last);
    end = std::max(first,last)+1;
    visible = std::min(page,end-low);
    position = std::clamp(position,low,end-visible);
    if (position != oldPosition)
        views::dispatch(at<P>(self,0x30),0x18,self,400);
    else if (low == oldLow && visible == oldPage && (end == oldEnd || !low))
        return;
    views::dispatch(self,0xb4);
}

extern "C" void __fastcall ClearPageArea(P self, void *, P canvas)
{
    actionIcons::rgb(canvas,0,0,0);
    raster::state(canvas).filled = 1;
    canvas[0x5e] &= ~8;
    SelectCanvasRaster(canvas,nullptr,canvas[0x5e] >> 4,-1);
    auto r = *game<raster::Region *>(0x564b38);
    if (canvas == gameView::windows().screen) {
        int x = at<int>(self,0x14), y = at<int>(self,0x18);
        r.left += x; r.right += x;
        r.top += y; r.bottom += y;
    }
    views::invoke(gameEntry::drawCanvasRectangle,canvas,r);
    controlPaint::enableTransparency(canvas);
}
