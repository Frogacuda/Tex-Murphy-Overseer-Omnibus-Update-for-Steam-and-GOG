extern "C" P __fastcall InitCachePanel(P self, void *)
{
    using namespace views;
    P rows = at<P>(self, 0x14) = allocate(56 * 4);
    P pixels = at<P>(self, 0x18) = allocate(15 * 0x1040);
    P canvas = at<P>(self, 4) = invoke<P>(0x4b785c, allocate(0xf8), 56, 56, rows, pixels);
    invoke(0x4ab37a, canvas, 56, 56);
    at<P>(self, 0) = raster::state(canvas).palette;
    P slots = at<P>(self, 0xce) = self + 0x29;
    std::memset(slots, 0, 15 * 11);
    for (int i = 0; i < 15; ++i, slots += 11, pixels += 0x1040) {
        at<short>(slots, 0) = -1;
        at<P>(slots, 6) = pixels;
        at<P>(slots, 2) = pixels + 1024;
    }
    at<int>(self, 0xde) = 0xfff0bdc1;
    at<int>(self, 0xd2) = -2;
    at<int>(self, 8) = at<int>(self, 12) = 0;
    at<P>(self, 0xe6) = FindBitmapFont(gameAbi::slot(gameSlot::resources), nullptr, 30008);
    self[0x10a] = 0;
    bool large = raster::state(gameView::windows().screen).height == 600;
    at<int>(self, 0xd6) = large ? 6 : 5;
    at<P>(self, 0xe2) = game<P>(large ? 0x53b358 : 0x53b2f0);
    static constexpr int bounds[][8] = {{15,129,273,452,45,88,88,107},{22,157,343,565,65,110,108,129}};
    std::memcpy(self + 0xea, bounds[large], sizeof(bounds[0]));
    return self;
}

extern "C" P __fastcall InitTravelDialog(P self, void *, P parent)
{
    using namespace views;
    InitDockPane(self, nullptr, parent, 2, game<P>(0x53c6c4), -1, -1, 0);
    at<P>(self, 0) = game<P>(0x52b788);
    std::memset(self + 0xe8, 0, 0x148 - 0xe8);
    P screen = gameView::windows().screen;
    bool large = at<int>(screen, 12) == 600;
    int points[][16] = {
        {70,0,320,0,320,107,178,107, 0,0,108,0,108,107,0,107},
        {88,0,399,0,399,134,222,134, 0,0,134,0,134,107,0,134}
    };
    for (int i = 0; i < 2; ++i)
        at<P>(self, 0xfc + i * 4) = invoke<P>(0x447050, allocate(0x50), points[large] + i * 8);
    static constexpr int sizes[][7] = {{159,110,289,23,33,382,223},{197,122,362,25,38,480,283}};
    std::memcpy(game<P>(0x564818), sizes[large], sizeof(sizes[0]));
    P entry = game<P>(large ? 0x53c5f0 : 0x53c590);
    for (int i = 0; i < 5; ++i, entry += 18) {
        P button = createStripButton(self, entry);
        if (!button) continue;
        gameUI::setOwnerDraw(button);
        if (*entry == 2) button[0xa0] |= 1;
        if (*entry == 4) at<P>(self, 0xf8) = button;
    }
    invoke(0x40646a, self, sizes[large][1]);
    at<P>(self, 0x110) = game<P(__cdecl *)(P,P)>(gameEntry::loadPanelArt)(nullptr, game<P>(0x53c6d0));
    P art = at<P>(self, 0x84);
    P panel = at<P>(self, 0x104) = dispatch<P>(screen, 0x1c, at<int>(art, 8), at<int>(art, 12));
    BlitCanvas(panel, nullptr, 0, 0, art);
    invoke(0x426d41, *game<P *>(0x53b118), self, panel, art);
    invoke(0x4c126f, self);
    return self;
}

namespace travelArt {
using views::invoke;
using actionIcons::rgb;
static raster::Region bounds(P self, int index) {
    P box = at<P>(self, 0xe2) + index * 8;
    return {at<short>(box,0),at<short>(box,2),at<short>(box,4),at<short>(box,6)};
}
static void move(P canvas, int x, int y) {
    raster::state(canvas).penX = x;
    raster::state(canvas).penY = y;
}
extern "C" void __fastcall PaintTravelIcon(P self, void *, int index, int id)
{
    if (unsigned(index) >= 12) return;
    auto &previous = at<signed char>(self,0x1c + index);
    int flags = *game<P>(0x564cd8);
    if (previous == id && self[0x10a] == flags) return;
    auto icon = [](int n) { return n < 0 ? -1 : int(*game<P>(0x53b139 + n * 9)); };
    int old = icon(previous), next = icon(id);
    previous = static_cast<signed char>(id);
    bool mark = at<int>(gameAbi::slot(gameSlot::settings),0x1cc) == 1;
    if (old == next && !mark) return;
    auto box = bounds(self,index);
    int x = box.left-2, y = box.top-2, r = box.right+2, btm = box.bottom+2;
    P canvas = at<P>(self,12);
    pieceBoard::key(canvas);
    if (old != next) {
        if (next < 0) {
            CopyCanvasRegion(canvas,nullptr,x-3,y-1,at<P>(self,8),{x-3,y-1,r+1,btm+1});
            return;
        }
        raster::state(canvas).filled = 0;
        rgb(canvas,0,0,0);
        DrawCanvasRectangle(canvas,nullptr,x,y,r,btm);
        DrawCanvasRectangle(canvas,nullptr,x+1,y+1,r-1,btm-1);
        rgb(canvas,68,68,100);
        move(canvas,x,btm+1);
        CanvasLineTo(canvas,nullptr,r+1,btm+1);
        CanvasLineTo(canvas,nullptr,r+1,y);
        if (P slot = invoke<P>(0x4269b9,self,next)) {
            P image = at<P>(self,4);
            at<P>(image,0x44) = at<P>(slot,2);
            at<P>(image,0x94) = at<P>(slot,6);
            BlitCanvas(canvas,nullptr,box.left,box.top,image);
        }
    }
    if (mark && next >= 0) {
        if (invoke<unsigned char>(0x4254f1,self,id) & flags) rgb(canvas,0,140,0);
        else rgb(canvas,8,8,8);
        DrawCanvasRectangle(canvas,nullptr,x-2,y,x-1,y+1);
    }
}

extern "C" void __fastcall ShowTravelPicture(P self, void *, int id)
{
    auto &previous = at<signed char>(self,0x28);
    if (previous == id) return;
    int old = previous < 0 ? previous : *game<P>(0x53b138 + previous * 9);
    int next = id < 0 ? -2 : *game<P>(0x53b138 + id * 9);
    previous = static_cast<signed char>(id);
    if (old == next) return;
    auto box = bounds(self,12);
    P canvas = at<P>(self,12), screen = gameView::windows().screen;
    if (next < 0) {
        CopyCanvasRegion(canvas,nullptr,box.left,box.top,at<P>(self,8),box);
        P resources = gameAbi::slot(gameSlot::resources);
        char text[81]{}, line[256]{};
        gameUI::getString(resources,83,text,80);
        P font = FindBitmapFont(resources,nullptr,30008);
        if (!font) return;
        pieceBoard::key(canvas);
        raster::state(canvas).font = font;
        rgb(canvas,224,224,224);
        int y = box.top + (box.height() - at<short>(font,0x13))/2;
        int width = at<int>(screen,12) == 600 ? 212 : 169;
        using Wrap = char *(__cdecl *)(char *,int,int,char *,int *,P,int);
        for (char *p = text; p && *p; y += 20) {
            int used = 0;
            char *end = game<Wrap>(gameEntry::wrapMovieCaption)(p,width,0,line,&used,font,0);
            if (p == text && end && *end) y -= 10;
            CopyBitmapText(canvas,nullptr,box.left+(width-used)/2,y,reinterpret_cast<P>(line));
            if (p == end) break;
            p = end;
        }
        invoke(0x4da4b2,resources,font);
        previous = -2;
        return;
    }
    pieceBoard::key(canvas);
    char name[64];
    std::snprintf(name,sizeof name,game<char *>(0x53b3c0),next);
    unsigned char picture[0x30]{};
    InitArchivePicture(picture,nullptr,game<char *>(0x53b3d0),name,0);
    if (P source = invoke<P>(gameEntry::tgaCanvas,picture,1,at<int>(screen,16))) {
        StretchCanvasRegion(canvas,nullptr,box,source,at<raster::Region>(source,0x20));
        if (at<int>(screen,12) == 480) {
            int x = box.left, y = box.top+119;
            SelectCanvasRaster(canvas,nullptr,0,-1);
            rgb(canvas,0,0,0);
            move(canvas,x,y);
            CanvasLineTo(canvas,nullptr,x+49,y+49);
            move(canvas,x,y+1);
            CanvasLineTo(canvas,nullptr,x+48,y+49);
        }
    }
    invoke(gameEntry::destroyTga,picture);
}
}
