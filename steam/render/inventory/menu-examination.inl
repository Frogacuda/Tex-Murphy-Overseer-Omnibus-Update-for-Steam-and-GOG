extern "C" P __fastcall InitConfigurationMenu(P self, void *, int mode)
{
    using namespace views;
    P screen = gameView::windows().screen;
    const auto art=native::ViewSpace::centered(at<int>(screen, 8),at<int>(screen, 12));
    int x = at<int>(self, 0x28) = art.x;
    int y = at<int>(self, 0x2c) = art.y;
    at<int>(self, 0x34) = mode;
    at<int>(self, 0x38) = 0;
    at<raster::Region>(self, 0x3c) = {x, y, x + int(art.w), y + int(art.h)};
    invoke(0x444bae, self);
    self[0x74] = 1;
    P page = at<P>(self, 0) = game<P(__cdecl *)(P,P)>(gameEntry::loadPanelArt)(game<P>(0x53d384), game<P>(0x53d37c));
    if (!page) return self;
    puzzle::keyArtwork(page);
    alignas(4) unsigned char image[48]{};
    invoke(gameEntry::initArchivePicture, image, game<P>(0x53d39c), game<P>(0x53d390), 0);
    P tabs = at<P>(self, 4) = invoke<P>(gameEntry::tgaCanvas, image, 2, at<int>(screen, 16));
    invoke(gameEntry::destroyTga, image);
    if (!tabs) return self;
    puzzle::keyArtwork(tabs);
    at<int>(self, 0x20) = at<int>(self, 0x24) = at<int>(self, 0x70) = 0;
    // The first two tab hit polygons are stored in reverse order.
    constexpr unsigned shapes[] = {0x53d328, 0x53d318, 0x53d338, 0x53d348, 0x53d358};
    for (int i = 0; i < 5; ++i) {
        P storage = allocate(0x50);
        if (!storage) return self;
        P tab = at<P>(self, 12 + 4*i) = invoke<P>(0x4470ac, storage, game<P>(shapes[i]));
        invoke(0x447304, tab, x, y);
    }
    invoke(0x446526, game<P>(gameSlot::profile), self + 0x4c);
    at<int>(self, 0x60) = *game<int *>(0x53e9f0);
    at<int>(self, 0x64) = *game<int *>(0x53e9ec);
    P settings = gameAbi::slot(gameSlot::settings);
    at<int>(self, 0x68) = gameView::preferences(settings).musicMuted;
    at<int>(self, 0x6c) = 0;
    invoke(gameEntry::saveGameOptions, settings);
    self[0x74] = 0;
    return self;
}

namespace examination {
static bool load(P self, char *path)
{
    using namespace views;
    if (at<int>(self, 0x25e)) {
        invoke(0x44b335, self);
        return true;
    }
    // Look up the basename inside the item archive before trying a loose file.
    char *name = path;
    for (char *s = path; *s; ++s)
        if (*s == ':' || *s == '/' || *s == '\\') name = s + 1;
    char member[128]{};
    std::snprintf(member, sizeof(member), "%s", name);
    char *archive = game<int(__cdecl *)(char *)>(0x449a37)(member) ? *game<char **>(0x53d494) : nullptr;
    P &image = at<P>(self, 0x18d);
    if (!at<int>(self, 0x262)) {
        image = LoadGifArtwork(archive, archive ? member : path);
        if (image) at<P>(image, 0x68) = at<P>(self, 0xd9);
        return image != nullptr;
    }
    P storage = allocate(0xb3);
    if (!storage) return false;
    P animation = at<P>(self, 0x189) = invoke<P>(0x472930, storage);
    controlPaint::Paint paint(nullptr);
    int x = at<int>(self, 0x272), y = at<int>(self, 0x276);
    raster::Region bounds{x, y, x + 639, y + 479};
    image = invoke<P>(gameEntry::extractCanvasRegion, paint.canvas, bounds);
    if (!image) return false;
    image[0x5e] &= ~8;
    SelectCanvasRaster(image, nullptr, image[0x5e] >> 4, -1);
    at<Pixel>(image, 0x90) = *game<Pixel *>(0x594058);
    at<int>(image, 0x58) = 1;
    DrawCanvasRectangle(image, nullptr, 0, 0, bounds.width()-1, bounds.height()-1);
    at<P>(image, 0x68) = at<P>(self, 0xd9);
    if (!invoke<int>(gameEntry::loadPuzzleAnimation, animation, archive ? archive : path, archive ? member : nullptr,
                     image, 0, 0, 256, 0)) return false;
    invoke(gameEntry::saveAnimationBackground, animation, 1);
    return true;
}
}

extern "C" void __fastcall BeginItemExamination(P self, void *)
{
    using namespace views;
    dispatch(self, 0xbc, at<int>(self, 0x272), at<int>(self, 0x276));
    char *path = reinterpret_cast<char *>(self + 0x109);
    game<void(__cdecl *)(int,int,char *)>(0x45ac82)(at<int>(self, 0x25a), self[0x27a], path);
    if (at<int>(self, 0x26e) && !examination::load(self, path)) {
        char message[320]{};
        std::snprintf(message, sizeof(message), "Examine item file not found: %.127s", path);
        diagnostics::log("%s", message);
        WindowMessageDialog(self, nullptr, game<char *>(0x53d4c4), path, 2);
        gameUI::endDialog(self, -1);
        return;
    }
    gameUI::startTimer(puzzle::manager(), self, 10, {60});
    at<int>(self, 0x105) = 1;
    if (at<int>(self, 0x266) >= 0) invoke(0x44af6f, self);
}
