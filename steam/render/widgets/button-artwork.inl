extern "C" int __fastcall LoadButtonArtwork(P self, void *, char *archive, char *name)
{
    using views::invoke;
    if (!archive || !name) return -1;
    P manager = gameAbi::slot(gameSlot::packReader);
    P file = invoke<P>(gameEntry::openGameArchive, manager, archive, 0);
    if (!file) return -1;
    alignas(4) unsigned char image[48]{};
    invoke(gameEntry::initArchivePicture, image, archive, name, 0);
    int depth = raster::state(gameView::windows().screen).bits;
    P canvas = at<P>(self, 0x8c) = invoke<P>(gameEntry::tgaCanvas, image, 2, depth);
    if (canvas) puzzle::keyArtwork(canvas);
    invoke(gameEntry::closeStream, manager, file);
    invoke(gameEntry::destroyTga, image);
    return canvas ? 0 : -1;
}

extern "C" void __fastcall PrintButtonCaption(P self, void *, char *text, P color, int dx, int dy)
{
    using views::invoke;
    P canvas = at<P>(self, 0x8c);
    int frames = at<int>(self, 0xc7);
    if (!canvas || frames <= 0) return;
    int height = raster::state(canvas).height / frames;
    Pixel pen{};
    unsigned rgb = color[0] | color[1] << 8 | color[2] << 16;
    views::dispatch<Pixel *>(canvas, 0x2c, &pen, rgb);
    bool smooth = raster::state(canvas).smoothFont && raster::state(canvas).bits >= 15;
    P font = at<P>(canvas, smooth ? 0x68 : 0x64);
    if (!font) return;
    int width = invoke<int>(smooth ? gameEntry::smoothTextWidth : gameEntry::bitmapTextWidth, font, text);
    int line = smooth ? at<P>(font, 0)[9] : at<short>(font, 0x13);
    auto half = [smooth](int gap) { return smooth ? int(unsigned(gap) >> 1) : gap / 2; };
    int x = half(raster::state(canvas).width - width);
    int y = (frames - 1) * height + half(height - line);
    // Button states are stacked vertically, with the resting state last.
    for (int i = 0; i < frames; ++i) {
        if (smooth) {
            controlPaint::position(canvas, x, y);
            invoke(gameEntry::drawText, canvas, text, 0);
        } else invoke(gameEntry::copyBitmapText, canvas, x, y, text);
        x += dx;
        y += dy - height;
    }
}

// Build the pressed artwork once. Button painting can sample this image
// repeatedly, including when the parent is itself an offscreen control.
extern "C" void __fastcall BuildPressedArtwork(P self, void *, char *name, int flags)
{
    using namespace controlPaint;
    using views::invoke;
    Paint paint(nullptr);
    Region bounds = at<Region>(self, 0x14);
    int pad = *game<int *>(0x55ea9c) / 2;
    P &image = at<P>(self, 0x88);
    puzzle::dispose(image);
    image = views::dispatch<P>(paint.canvas, 0x1c, bounds.width(), bounds.height());
    if (!image) return;
    SelectCanvasRaster(image, nullptr, 0, -1);
    CopyCanvasRegion(image, nullptr, 0, 0, paint.canvas, bounds);
    if (!name || !*name) {
        if (P normal = at<P>(self, 0x84)) {
            int w = std::min(bounds.width() - 2 * pad, at<int>(normal, 8));
            int h = std::min(bounds.height() - 2 * pad, at<int>(normal, 12));
            if (w > 0 && h > 0)
                CopyCanvasRegion(image, nullptr, pad / 2, pad / 2, normal, {0, 0, w - 1, h - 1});
        }
        return;
    }

    int inset = self[0x94] ? 2 * pad : 0;
    int w = bounds.width() - inset, h = bounds.height() - inset;
    if (w <= 0 || h <= 0) return;
    pictureFiles::Picture file{};
    P picture = reinterpret_cast<P>(&file);
    InitFilePicture(picture, nullptr, name, 0);
    if (P source = invoke<P>(gameEntry::tgaCanvas, picture, 1, at<int>(image, 16))) {
        Region src = at<Region>(source, 0x20);
        std::swap(src.top, src.bottom);
        StretchCanvasRegion(image, nullptr, {pad, pad, pad + w - 1, pad + h - 1}, source, src);
    }
    invoke(gameEntry::destroyTga, picture);
    self[0x92] = static_cast<unsigned char>(flags);
    if (!(flags & 2) || pad <= 0) return;

    // Preserve the corner ordering and the extra inner row along the bottom.
    for (int side = 0; side < 4; ++side) {
        int level = side < 2 ? 200 : 0;
        actionIcons::rgb(image, level, level, level);
        float opacity = 80;
        for (int i = 0; i < pad + (side == 2); ++i, opacity -= 70.f / pad) {
            SelectCanvasRaster(image, nullptr, 5, int(opacity));
            int a = pad + i, right = pad + w - i - 1, bottom = pad + h - i - 1;
            position(image, side == 3 ? right : a, side == 2 ? bottom : a);
            CanvasLineTo(image, nullptr, side == 1 ? a : right, side == 0 ? a : bottom);
        }
    }
}

extern "C" void __fastcall BuildNormalArtwork(P self, void *, char *name, int flags)
{
    using namespace controlPaint;
    using views::invoke;
    int &pending=*game<int *>(0x55eab8);
    int resource=pending;
    report("Button art control=%p id=%d resource=%d flags=%d", self,at<int>(self,0x24),resource,flags);
    pending=-1;
    P &image=at<P>(self,0x84);
    puzzle::dispose(image);
    image=nullptr;
    bool bevel=(flags&2)!=0;
    {
        Paint paint(nullptr);
        if (flags&16) gameUI::disableWindow(self);
        if ((flags&3) && paint.canvas) {
            pictureFiles::Picture data{};
            P file=reinterpret_cast<P>(&data);
            if (resource!=-1) invoke(0x4dafc2,file,resource);
            else if (name && *name) InitFilePicture(file,nullptr,name,0);
            else return;
            P screen=gameView::windows().screen;
            if (P source=invoke<P>(gameEntry::tgaCanvas,file,1,at<int>(screen,16))) {
                Region bounds=at<Region>(self,0x14);
                int pad=self[0x94] ? *game<int *>(0x55ea9c) : 0;
                int w=bevel ? bounds.width()-pad : at<int>(source,8);
                int h=bevel ? bounds.height()-pad : at<int>(source,12);
                if (w>0 && h>0) image=views::dispatch<P>(screen,0x1c,w,h);
                if (image) {
                    Region src=at<Region>(source,0x20), dst={0,0,w-1,h-1};
                    if (bevel && (flags&8)) dst=src;
                    char suffix=name && *name ? name[std::strlen(name)-1] : 0;
                    if (suffix=='a' || (!bevel && suffix=='A')) std::swap(src.top,src.bottom);
                    StretchCanvasRegion(image,nullptr,dst,source,src);
                    if (bevel) {
                        int depth=w/20;
                        for (int side=0;side<4;++side) {
                            int level=side<2 ? 200 : 0;
                            actionIcons::rgb(image,level,level,level);
                            float opacity=160;
                            for (int i=0;i<depth;++i,opacity-=150.f/depth) {
                                SelectCanvasRaster(image,nullptr,5,int(opacity));
                                int r=w-1-i,b=h-1-i;
                                position(image,side==3?r:i,side==2?b:i);
                                CanvasLineTo(image,nullptr,side==1?i:r,side==0?i:b);
                            }
                        }
                    }
                }
            }
            invoke(gameEntry::destroyTga,file);
        }
        self[0x92]=static_cast<unsigned char>(flags);
    }
    if (!bevel) {
        if (gameUI::isVisible(self)) views::dispatch(self,0xb4);
    } else if (image) {
        char empty[]="";
        BuildPressedArtwork(self,nullptr,self[0x94]?empty:name,flags);
    }
}
