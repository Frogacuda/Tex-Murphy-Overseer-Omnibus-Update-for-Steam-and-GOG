namespace puzzle
{
static void keyArtwork(P image)
{
    at<Pixel>(image, 0xd4) = actionIcons::rgb(image, 252, 0, 252);
    image[0x5e] |= 8;
    SelectCanvasRaster(image, nullptr, image[0x5e] >> 4, -1);
}
}

extern "C" void __fastcall LabelPatternButton(P self, void *)
{
    using views::invoke;
    char text[32]{};
    invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), 29, text, 30);
    P button = invoke<P>(gameEntry::dialogItem, self, 1);
    P font = at<P>(self, 0x196);
    if (P art = at<P>(button, 0x8c)) {
        puzzle::keyArtwork(art);
        at<P>(art, 0x64) = font;
        invoke(0x4cdc6e, button, text, self + 0x19e, at<int>(self, 0x1a1), at<int>(self, 0x1a5));
        return;
    }
    auto bounds = at<raster::Region>(button, 0x14);
    int width = abs(bounds.right - bounds.left) + 1;
    int height = abs(bounds.bottom - bounds.top) + 1;
    int x = bounds.left - at<int>(self, 0x14) + (width - invoke<int>(gameEntry::bitmapTextWidth, font, text)) / 2;
    int y = bounds.top - at<int>(self, 0x18) + (height - at<short>(font, 0x13)) / 2;
    P canvas = at<P>(self, 0x101);
    at<P>(canvas, 0x64) = font;
    Pixel color{};
    views::dispatch<Pixel *>(canvas, 0x2c, &color, at<unsigned>(self, 0x19e) & 0xffffff);
    invoke(0x4a79d7, canvas, x, y, text);
}

extern "C" void __fastcall StartPatternDialog(P self, void *)
{
    using views::invoke;
    P screen = at<P>(puzzle::manager(), 0x1c);
    auto bounds = at<raster::Region>(self, 0x14);
    int x = (at<int>(screen, 8) - abs(bounds.right - bounds.left) - 1) / 2;
    int y = (at<int>(screen, 12) - abs(bounds.bottom - bounds.top) - 1) / 2;
    P indicator = at<P>(self, 0x1b9);
    if (indicator && y) y = std::max(y, at<int>(indicator, 0x20) + 1);
    views::dispatch(self, 0xbc, x, y);
    at<P>(self, 0x1bd) = invoke<P>(gameEntry::dialogItem, self, 2044);
    LabelPatternButton(self, nullptr);
    views::dispatch(self, 0xe8);
    if (self[0x195] & 1) invoke(0x4c801f, puzzle::manager(), self, 100, 500);
    invoke(0x4c801f, puzzle::manager(), self, 101, 1000);
    invoke(0x4c801f, puzzle::manager(), self, 231, 100);
}

extern "C" int __fastcall ReadPatternFrames(P self, void *)
{
    using views::invoke;
    P definition = game<P>(0x53c868) + at<int>(self, 0x105) * 92;
    char *archive = at<char *>(definition, 4);
    char *pattern = at<char *>(definition, 12);
    P manager = gameAbi::slot(gameSlot::packReader);
    P file = invoke<P>(gameEntry::openGameArchive, manager, archive, 0);
    int count = at<int>(self, 0x189);
    int loaded = 0;
    while (loaded < count && loaded < 10) {
        char name[64]{};
        if (sprintf_s(name, pattern, loaded) < 0) break;
        alignas(4) unsigned char image[48]{};
        invoke(gameEntry::initArchivePicture, image, archive, name, 0);
        int depth = at<int>(at<P>(puzzle::manager(), 0x1c), 16);
        P canvas = invoke<P>(gameEntry::tgaCanvas, image, 2, depth);
        invoke(gameEntry::destroyTga, image);
        if (!canvas) break;
        P slot = self + 0x139 + loaded * 8;
        at<P>(slot, 0) = canvas;
        puzzle::keyArtwork(canvas);
        at<int>(slot, 4) = definition[0x11];
        ++loaded;
    }
    if (file) invoke(gameEntry::closeStream, manager, file);
    return loaded == count ? 0 : 1;
}
