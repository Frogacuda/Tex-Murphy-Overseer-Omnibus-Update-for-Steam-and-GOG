extern "C" void __fastcall KeepSequencePrefix(P self, void *)
{
    int &length = at<int>(self, 0x4e3);
    P entered = self + 0x4e7;
    const P target = self + 0x111;
    if (length < 0 || length > 19) length = 0;
    // A failed attempt can end with the beginning of the next one.
    int skip = 0;
    while (skip < length && memcmp(entered + skip, target, length - skip)) ++skip;
    length -= skip;
    if (skip) memmove(entered, entered + skip, length);
    memset(entered + length, 0, 21 - length);
}

extern "C" void __fastcall ClickSequenceKey(P self, void *, P sender, int event)
{
    int id = at<int>(sender, 0x24);
    if (id == 1 || id == 2) {
        if (event == 100) views::invoke(gameEntry::endDialog, self, 0);
        return;
    }
    int &length = at<int>(self, 0x4e3);
    if (id < 2200 || id > 2205 || unsigned(length) >= 19) return;
    P entered = self + 0x4e7;
    entered[length++] = static_cast<unsigned char>('0' + id - 2200);
    entered[length] = 0;
    if (!memcmp(entered, self + 0x111, length + 1)) {
        *game<P>(0x5677f7) = 1;
        views::invoke(gameEntry::endDialog, self, 0);
        return;
    }
    KeepSequencePrefix(self, nullptr);
}

extern "C" P __fastcall InitConfigurationDialog(P self, void *, P owner, P image)
{
    using views::invoke;
    views::init(self, 1026, 0x52a890);
    at<P>(self, 0x109) = owner;
    P palette = at<P>(self, 0x105) = *game<P *>(0x53e860);
    at<int>(self, 12) = 0;
    at<P>(self, 0x101) = image;
    at<Pixel>(image, 0xd4) = actionIcons::rgb(image, 252, 0, 252);
    image[0x5e] |= 8;
    SelectCanvasRaster(image, nullptr, image[0x5e] >> 4, -1);
    alignas(4) unsigned char tga[48]{};
    invoke(gameEntry::initArchivePicture, tga, game<P>(0x53aa10), game<P>(0x53aa04), 0);
    int depth = at<int>(at<P>(puzzle::manager(), 0x1c), 16);
    at<P>(self, 0x10d) = invoke<P>(gameEntry::tgaCanvas, tga, 2, depth);
    invoke(gameEntry::customizeDialog, self, image, 0, palette, 8, 16, 0, 0, 640, 480);
    invoke(gameEntry::destroyTga, tga);
    return self;
}
