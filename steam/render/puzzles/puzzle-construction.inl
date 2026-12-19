namespace puzzle
{
static void initBoard(P self, int id, unsigned table)
{
    views::invoke<P>(0x4302f0, self, id);
    at<P>(self, 0) = game<P>(table);
}
static void initPattern(P self, int id, unsigned table)
{
    views::invoke<P>(0x440340, self, id);
    at<P>(self, 0) = game<P>(table);
}
static void frames(P self, unsigned archive, unsigned pattern, int count)
{
    views::invoke(0x44181e, self, game<P>(archive), game<P>(pattern), count, 0);
}
}

extern "C" P __fastcall InitJigsawPanel(P self, void *)
{
    using views::invoke;
    puzzle::initBoard(self, 10, 0x52cbb0);
    at<int>(self, 0x120f) = at<int>(self, 0x1213) = 0;
    alignas(4) unsigned char image[0x30]{};
    invoke<P>(gameEntry::initArchivePicture, image, game<P>(0x53fb20), game<P>(0x53fb10), 0);
    P canvas = at<P>(puzzle::manager(), 0x1c);
    at<P>(self, 0x120b) = invoke<P>(gameEntry::tgaCanvas, image, 2, at<int>(canvas, 0x10));
    invoke(0x432f84, self, game<P>(0x53fb38), game<P>(0x53fb2c), 1, 0);
    invoke(gameEntry::destroyTga, image);
    return self;
}

extern "C" P __fastcall InitBrickPanel(P self, void *)
{
    puzzle::initBoard(self, 9, 0x52a970);
    P image = game<P(__cdecl *)(P,P)>(gameEntry::loadPanelArt)(game<P>(0x53aa6c), game<P>(0x53aa60));
    if (!image) {
        self[0x120a] = 1;
        return self;
    }
    for (unsigned offset : {0x101, 0x105})
        views::invoke(gameEntry::blitCanvas, at<P>(self, offset), 110, 110, image);
    puzzle::dispose(image);
    self[0x123a] = 255;
    self[0x1239] = self[0x1238] = 0;
    return self;
}

extern "C" P __fastcall InitLetterDial(P self, void *, int variant)
{
    using views::invoke;
    puzzle::initPattern(self, variant + 4, 0x52cfc0);
    at<int>(self, 0x4e5) = variant;
    at<int>(self, 0x4e9) = at<int>(self, 0x4ed) = 0;
    memcpy(self + 0x4db, "     ", 6);
    if (!variant) at<int>(self, 0x1c1) += 2;
    P state = game<P>(gameSlot::profile);
    if (invoke<int>(0x446a3b, state, 4) || invoke<int>(0x446a3b, state, 5)) {
        puzzle::dispose(at<P>(self, 0x1b9), 0x9c);
        at<P>(self, 0x1b9) = nullptr;
        *game<P>(0x5677f7) = 1;
    }
    at<P>(self, 0x4e1) = invoke<P>(gameEntry::readSmoothFont, gameAbi::slot(gameSlot::resources), game<P>(0x53fe48), game<P>(0x53fe3c));
    return self;
}

extern "C" P __fastcall InitGearPanel(P self, void *)
{
    puzzle::initPattern(self, 6, 0x52ab80);
    // Three gear records, three hit regions and their selection state.
    memset(self + 0x4db, 0, 0x65f - 0x4db);
    puzzle::frames(self, 0x53acb4, 0x53aca8, 1);
    return self;
}

extern "C" P __fastcall InitKeypadPuzzle(P self, void *, int variant)
{
    if (unsigned(variant) > 2) variant = 0;
    puzzle::initPattern(self, variant + 10, 0x52a798);
    at<int>(self, 0x4db) = variant;
    int &count = at<int>(self, 0x4df);
    count = 4 + variant;
    for (int i = 0; i < count; ++i) {
        P storage = views::allocate(0x50);
        if (!storage) {
            count = i;
            self[0x4da] = 1;
            break;
        }
        P region = views::invoke<P>(0x4470ac, storage, game<P>(0x53a990) + i * 16);
        at<P>(self, 0x4fc + i * sizeof(P)) = region;
        views::invoke(0x447304, region, 0, 0);
    }
    at<int>(self, 0x4e3) = 0;
    memset(self + 0x4e7, 0, 21);
    puzzle::frames(self, 0x53a9f8, 0x53a9f0, 6);
    return self;
}

extern "C" P __fastcall InitPhonePuzzle(P self, void *, int mode)
{
    puzzle::initPattern(self, 1, 0x52b1d8);
    at<int>(self, 0x4ec) = mode;
    memset(self + 0x4db, 0, 17);
    at<int>(self, 0x4fc) = 0;
    at<int>(self, 0x500) = 11;
    at<int>(self, 0x504) = 0;
    at<int>(self, 0x508) = 2;
    at<int>(self, 0x50c) = 0;
    at<int>(self, 0x510) = 10;
    at<int>(self, 0x51c) = at<int>(self, 0x527) = 0;
    P label = self + 0x111;
    P split = static_cast<P>(memchr(label, ' ', 40));
    if (split) *split++ = 0;
    at<P>(self, 0x4f8) = split ? split : label;
    at<P>(self, 0x4f4) = label;
    at<int>(self, 0x4f0) = 1;
    puzzle::frames(self, 0x53aff8, 0x53afec, 13);
    return self;
}

extern "C" P __fastcall InitTextPuzzle(P self, void *, int variant)
{
    using views::invoke;
    puzzle::initPattern(self, variant + 15, 0x52c240);
    at<int>(self, 0x5f9) = at<int>(self, 0x5fd) = -1;
    self[0x609] = 0;
    P resources = gameAbi::slot(gameSlot::resources);
    at<P>(self, 0x605) = invoke<P>(gameEntry::readSmoothFont, resources, game<P>(0x53d91c), game<P>(0x53d910));
    at<P>(self, 0xd9) = *game<P *>(0x53e864);
    memset(self + 0x4f5, 0, 5 * 26);
    for (int i = 0; i < 5; ++i)
        invoke<char *>(gameEntry::getString, resources, 640 + i, self + 0x4f5 + i * 26, 26);
    if (!variant) at<int>(self, 0x1c1) += 2;
    invoke<char *>(gameEntry::getString, resources, 645, self + 0x4db, 26);
    return self;
}
