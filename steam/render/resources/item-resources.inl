namespace itemResources {
using views::invoke;
using views::dispatch;
static P screen() { return at<P>(puzzle::manager(), 0x1c); }

struct Picture {
    alignas(4) unsigned char file[48]{};
    P image;
    Picture(bool travel, int id, int mode)
    {
        char name[32]{};
        sprintf_s(name, travel ? "trav%03d.gif" : "inv%03d.gif", id);
        invoke(gameEntry::initArchivePicture, file, game<P>(travel ? 0x53b3f0 : 0x53f6c4), name, 0);
        image = invoke<P>(gameEntry::tgaCanvas, file, mode, at<int>(screen(), 16));
    }
    ~Picture() { invoke(gameEntry::destroyTga, file); }
};

static void thumbnail(P self, int id, bool travel)
{
    int find = travel ? 0x4269b9 : 0x467f13;
    if (invoke<P>(find, self, id)) return;
    P slot = invoke<P>(find, self, -1);
    if (!slot) {
        slot = invoke<P>(travel ? 0x427730 : 0x4685c8, self);
        if (!slot) return;
        invoke(travel ? 0x426a60 : 0x467fbc, self, slot);
    }
    Picture art(travel, id, 1);
    if (!art.image) return;
    // The cache owns the indexed 56 x 56 image and its full palette.
    memcpy(at<P>(slot, 2), at<P>(art.image, 0x44), 56*56);
    memcpy(at<P>(slot, 6), at<P>(art.image, 0x94), 256*4);
    slot[10] = 1;
    at<short>(slot, 0) = static_cast<short>(id);
}

extern "C" void __fastcall CacheTravelThumbnail(P self, void *, int id)
{
    thumbnail(self, id, true);
}

extern "C" void __fastcall CacheItemThumbnail(P self, void *, int id)
{
    thumbnail(self, id, false);
}

extern "C" void __cdecl SetCarriedItem(int id)
{
    P &image = *game<P *>(0x53c770);
    image = nullptr;
    if (id != -1) {
        // Mode 2 transfers ownership to the drag overlay.
        Picture art(false, id, 2);
        image = art.image;
    }
    int width = *game<int *>(0x53c78c) = image ? at<int>(image, 8) : 0;
    int height = *game<int *>(0x53c790) = image ? at<int>(image, 12) : 0;
    int x = *game<int *>(0x53c794) = image ? 45 : 0;
    int y = *game<int *>(0x53c798) = image ? 37 : 0;
    *game<int *>(0x53c79c) = at<int>(screen(), 8) - width + x;
    *game<int *>(0x53c7a0) = at<int>(screen(), 12) - height + y;
    *game<int *>(0x53c77c) = *game<int *>(0x53c780) = 0;
    at<short>(sceneEvents::inventory(), 0x31e) = static_cast<short>(id);
    *game<int *>(0x53c778) = 0;
    *game<int *>(0x53c7b8) = 1;
}

extern "C" void __cdecl FormatItemTitle(P item, char *out, unsigned capacity)
{
    if (!capacity) return;
    char text[257]{};
    auto append = [&](int id) {
        int used = static_cast<int>(strlen(text));
        if (used < 256) invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), id, text+used, 256-used);
    };
    if (!item[0xdd]) append(5000 + at<unsigned short>(item, 0xd9));
    else if (int id = at<unsigned short>(item, 0xdb)) {
        if (game<P>(0x53f948)[id/8] & (1 << (id%8))) append(18);
        append(6000+id);
    } else append(19);
    size_t n = std::min<size_t>(capacity-1, strlen(text));
    memcpy(out, text, n);
    out[n] = 0;
}

extern "C" P __fastcall InitExaminationDialog(P self, void *)
{
    invoke(gameEntry::initGameDialog, self, 1006, 0, 0);
    invoke(0x48d9d0, self+0x199);
    at<raster::Region>(self, 0x27f) = {};
    at<raster::Region>(self, 0x297) = {};
    at<P>(self, 0) = game<P>(0x52be48);
    P font = at<P>(self, 0x101) = *game<P *>(0x53e860);
    for (int field : {0x189, 0x18d, 0x191, 0x27b, 0x105}) at<P>(self, field) = nullptr;
    at<int>(self, 0x252) = -1;
    ExamineLayout(self, screen());
    invoke(gameEntry::customizeDialog, self, 0, 0, font, 8, 16, 0, 0, 640, 480);
    return self;
}

extern "C" void __fastcall DestroyExaminationDialog(P self, void *)
{
    at<P>(self, 0) = game<P>(0x52be48);
    if (P animation = at<P>(self, 0x189)) {
        invoke(0x47298f, animation);
        helpEvents::release(animation);
    }
    if (P image = at<P>(self, 0x18d)) dispatch(image, 0x20, 1);
    for (int field : {0x191, 0x27b})
        if (P memory = at<P>(self, field)) helpEvents::release(memory);
    int cue = at<int>(self, 0x252);
    if (cue != -1) StopCue(gameAbi::slot(gameSlot::mixer), nullptr, cue);
    invoke(0x48da96, self+0x199);
    invoke(0x4c21e5, self);
}

extern "C" void __fastcall CloseExaminationDialog(P self, void *)
{
    invoke(gameEntry::killTimer, puzzle::manager(), 10, self);
    if (at<int>(self, 0x266) >= 0) {
        P captions = at<P>(sceneEvents::root(), 0xc4);
        invoke(gameEntry::clearVoiceCaption, captions);
        captions[0x127] = self[0x2a7];
        invoke(0x49b864, captions, at<unsigned>(self, 0x2a8) & 0xffffff);
        invoke(0x49b7d7, captions, at<unsigned short>(self, 0x2ab) | (self[0x2ad] << 16));
        const auto &box = at<raster::Region>(self, 0x297);
        invoke(0x49b8be, captions, box.left, box.top, abs(box.right-box.left)+1, abs(box.bottom-box.top)+1);
    }
    if (!at<int>(self, 0x24e)) {
        StopCue(gameAbi::slot(gameSlot::mixer), nullptr, at<int>(self, 0x252));
        at<int>(self, 0x252) = -1;
    }
    invoke(gameEntry::endDialog, self, 2);
}
}

template<class Visit>
static void visibleInventory(P self, Visit visit)
{
    P list = game<P>(0x567d97);
    int first = at<short>(list, 2);
    int count = (std::min)(int(at<short>(list, 0)) - first, at<int>(self, 0x302));
    for (int i = 0; first >= 0 && i < count; ++i) {
        int id = at<short>(list, 10 + 2 * (first + i));
        if (id != -1) visit(id);
    }
}

extern "C" void __fastcall MarkVisibleInventory(P self, void *)
{
    for (int i = 0; i < 36; ++i) {
        auto &flags = self[0x16a + i * 11 + 10];
        if (!(flags & 2)) flags &= ~1;
    }
    visibleInventory(self, [self](int id) {
        if (P slot = views::invoke<P>(0x467f13, self, id)) slot[10] |= 1;
    });
}

extern "C" void __fastcall CacheVisibleInventory(P self, void *)
{
    using views::invoke;
    P reader = gameAbi::slot(gameSlot::packReader);
    P archive = invoke<P>(gameEntry::openGameArchive, reader, game<P>(0x53f6cc), 0);
    if (!at<P>(self, 8)) {
        alignas(4) unsigned char image[48]{};
        invoke(gameEntry::initArchivePicture, image, game<P>(0x53f6e4), game<P>(0x53f6d4), 0);
        at<P>(self, 8) = invoke<P>(gameEntry::tgaCanvas, image, 2, at<int>(itemResources::screen(), 16));
        invoke(gameEntry::destroyTga, image);
    }
    MarkVisibleInventory(self, nullptr);
    visibleInventory(self, [self](int id) { itemResources::CacheItemThumbnail(self, nullptr, id); });
    if (archive) invoke(gameEntry::closeStream, reader, archive);
}
