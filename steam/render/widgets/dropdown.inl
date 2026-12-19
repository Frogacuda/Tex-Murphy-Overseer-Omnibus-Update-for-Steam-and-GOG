namespace dropdown {
using raster::Region;
using views::invoke;

int lineHeight()
{
    P screen = at<P>(puzzle::manager(), 0x1c);
    return at<P>(at<P>(screen, 0x68), 0)[9] + 4;
}

Region button(Region box, int line)
{
    return {box.right - line + 1, box.top, box.right, box.bottom - 1};
}
}

extern "C" P __fastcall InitDropdown(P self, void *, int x, int y, int width, int height,
                                    P parent, int id, unsigned style)
{
    using namespace dropdown;
    at<Region>(self, 0x14) = {};
    at<P>(self, 0) = game<P>(0x52a000);
    at<P>(self, 12) = nullptr;
    invoke(0x4bec1f, self, x, y, width, height, parent, id, style);
    at<Region>(self, 0x84) = {};
    at<Region>(self, 0x94) = {};
    at<P>(self, 0) = game<P>(0x52e990);
    at<int>(self, 0xa4) = at<int>(self, 0xa8) = 0;
    int line = lineHeight();
    at<Region>(self, 0x94) = {x, y, x + width - line - 2, y + line - 2};
    invoke(gameEntry::windowSize, self, x + width - 1, y + line - 1, 1);
    int rows = height - line;
    if (rows < line * 3) rows = line * 3;
    auto screen = at<Region>(at<P>(puzzle::manager(), 4), 0x14);
    auto box = at<Region>(self, 0x14);
    int top = box.bottom + rows > screen.height() ? box.top - rows - 1 : box.bottom + 1;
    unsigned flags = (at<unsigned>(self, 0x2c) & 0x200) | (style & 4) | 0x80000003u;
    P storage = views::allocate(0xe4);
    P list = storage ? invoke<P>(gameEntry::initListControl, storage, x, top, width, rows, self, 0x198f, flags) : nullptr;
    at<P>(self, 0xac) = list;
    if (list) {
        invoke(gameEntry::disableWindow, list);
        if (top < box.top)
            views::dispatch(list, 0xbc, x, box.top - at<Region>(list, 0x14).height());
        invoke(gameEntry::setRestore, list);
    }
    at<Region>(self, 0x84) = button(box, line);
    std::memcpy(self + 0x71, self + 0x56, 3);
    std::memset(self + 0x74, 240, 3);
    return self;
}

extern "C" void __fastcall PaintDropdownButton(P self, void *, P canvas, int released)
{
    using namespace dropdown;
    Region box = at<Region>(self, 0x84);
    invoke(released ? gameEntry::raiseBorder : gameEntry::lowerBorder, self, canvas, box);
    invoke(gameEntry::selectCanvasRaster, canvas, 0, -1);
    controlPaint::pen(self, canvas, 0x50);
    at<int>(canvas, 0x58) = 1;
    invoke(gameEntry::drawCanvasRectangle, canvas, box.left + 1, box.top + 1, box.right - 1, box.bottom - 1);
    int x = box.left + box.width() / 2 + 1 + !released;
    int y = box.top + box.height() / 2 + 4 + !released;
    if (self[0x2c] & 8) controlPaint::pen(self, canvas, 0x6b);
    else at<unsigned>(canvas, 0x90) = *game<unsigned *>(0x594058);
    at<int>(canvas, 0x4c) = x - 4;
    at<int>(canvas, 0x50) = y;
    invoke(gameEntry::canvasLineTo, canvas, x + 2, y);
    drawArrowHead(canvas, x - 1, y - 1);
}

extern "C" void __fastcall PaintDropdown(P self, void *)
{
    using namespace dropdown;
    if (!invoke<int>(gameEntry::isVisible, self)) return;
    auto box = at<Region>(self, 0x14);
    int line = lineHeight();
    at<Region>(self, 0x94) = {box.left, box.top, box.right - line - 2, box.top + line - 2};
    at<Region>(self, 0x84) = button(box, line);
    controlPaint::Paint paint(self);
    P canvas = paint.canvas;
    PaintDropdownButton(self, nullptr, canvas, 1);
    invoke(0x4e0adb, self, canvas);
}

static void loadPointerStrip(P self, P file, int count, int left, int top, int delay, int stride)
{
    using views::invoke;
    P screen = at<P>(puzzle::manager(), 0x1c);
    if (P src = invoke<P>(gameEntry::tgaCanvas, file, 1, at<int>(screen, 16))) {
        P strip = raster::artwork(screen, src, (pictureFiles::picture(file).flip & 1) != 0);
        at<P>(self, 12) = strip;
        if (strip) {
            invoke(0x4e236a, self, strip, count, left, top, delay, stride, actionIcons::rgb(strip, 252, 0, 252));
        }
    }
    invoke(gameEntry::destroyTga, file);
}

extern "C" P __fastcall InitPictureStrip(P self, void *, char *path, int count, int left,
                                         int top, int delay, int stride)
{
    using views::invoke;
    at<int>(self, 0x24) = at<int>(self, 0x138) = 0;
    at<P>(self, 12) = nullptr;
    if (count <= 0) return self;
    alignas(4) unsigned char file[48]{};
    InitFilePicture(file, nullptr, path, 0);
    loadPointerStrip(self,file,count,left,top,delay,stride);
    return self;
}

extern "C" P __fastcall InitPointerStyle(P self, void *, unsigned style, const char *archive)
{
    using views::invoke;
    at<int>(self,0x24) = at<int>(self,0x138) = 0;
    P &strip = at<P>(self,12);
    strip = nullptr;
    char *path = reinterpret_cast<char *>(self+0x30);
    if (archive) memmove(path,archive,strnlen_s(archive,255));
    path[archive ? strnlen_s(archive,255) : 0] = 0;
    auto systemPointer = [&](unsigned id) {
        invoke(0x4e2450,self,LoadCursorA(nullptr,MAKEINTRESOURCEA(id)));
    };
    static const unsigned cursors[] = {32512,32514,32645,32642,32644};
    if (style<5) {
        systemPointer(cursors[style]);
    } else if (style==5) {
        strip = game<P(__cdecl *)(char *,char *)>(gameEntry::loadPanelArt)(
            *path ? path : nullptr,game<char *>(*path ? 0x55eb3c : 0x55eb48));
        if (strip) invoke(0x4e236a,self,strip,2,0,0,1000000,1,actionIcons::rgb(strip,255,0,255));
        else systemPointer(32512);
    } else if (style==6) {
        alignas(4) unsigned char file[48]{};
        if (*path) InitArchivePicture(file,nullptr,path,game<char *>(0x55eb88),0);
        else InitFilePicture(file,nullptr,game<char *>(0x55eb94),0);
        loadPointerStrip(self,file,15,10,10,1,1);
        if (!strip) systemPointer(32514);
    } else systemPointer(32512);
    return self;
}

extern "C" P __cdecl LoadPanelArt(char *archive, char *name)
{
    if (!name || !*name) return nullptr;
    alignas(4) unsigned char file[48]{};
    if (archive) InitArchivePicture(file,nullptr,archive,name,0);
    else InitFilePicture(file,nullptr,name,0);
    P screen = at<P>(puzzle::manager(),0x1c);
    P src = views::invoke<P>(gameEntry::tgaCanvas,file,1,at<int>(screen,16));
    // Panel art uses the filename suffix to select bottom-up TGA storage.
    char suffix = name[strlen(name)-1];
    P image = src ? raster::artwork(screen,src,suffix=='a'||suffix=='A') : nullptr;
    views::invoke(gameEntry::destroyTga,file);
    return image;
}

static void drawDropdownLabel(P self, P canvas)
{
    using namespace controlPaint;
    P list = at<P>(self,0xac);
    int index = invoke<int>(gameEntry::currentSelection,list);
    bool focused = at<P>(puzzle::manager(),8)==self;
    bool disabled = (self[0x2c]&8)!=0;
    Region box = at<Region>(self,0x94);
    invoke(focused ? gameEntry::raiseBorder : gameEntry::lowerBorder,self,canvas,box);
    at<int>(canvas,0x58) = 1;
    pen(self,canvas,focused ? 0x71 : disabled ? 0x6e : 0x50);
    Region inside{box.left+1,box.top+1,box.right-1,box.bottom-1};
    invoke(gameEntry::drawCanvasRectangle,canvas,inside);
    const char *fallback = index<0 ? dispatch<const char *>(self,0xcc) : nullptr;
    if (index<0 && !fallback) return;
    auto &clip = at<Region>(canvas,0x20);
    if (self[0x2d]&2) {
        clip = intersectInclusive(inside,at<Region>(canvas,0x30));
        int flags = 32 | (disabled ? 4 : 0) | (focused ? 16 : 0);
        DrawItem item{self,canvas,inside,0x85,at<int>(self,0x24),index,flags,
                      invoke<unsigned>(0x4e5370,list,index)};
        dispatch(at<P>(self,0x30),0x80,&item);
        return;
    }
    char label[256]{};
    if (fallback) strncpy_s(label,fallback,_TRUNCATE);
    else invoke(0x4e5439,list,index,label,256);
    label[255] = 0;
    if (char *tab = strchr(label,9)) *tab = 0;
    pen(self,canvas,disabled ? 0x6b : focused ? 0x65 : 0x5c);
    Region text{box.left+2,box.top+2,box.right-2,box.bottom-2};
    clip = intersectInclusive(text,at<Region>(canvas,0x30));
    at<int>(canvas,0x4c) = text.left;
    at<int>(canvas,0x50) = text.top;
    invoke(gameEntry::drawText,canvas,label,0);
}

extern "C" void __fastcall PaintDropdownSelection(P self, void *, P canvas)
{
    if (!views::invoke<int>(gameEntry::isVisible,self)) return;
    if (canvas) drawDropdownLabel(self,canvas);
    else {
        controlPaint::Paint paint(self);
        drawDropdownLabel(self,paint.canvas);
    }
}
