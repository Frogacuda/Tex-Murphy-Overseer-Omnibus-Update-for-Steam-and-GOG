extern "C" P __fastcall InitVideoPuzzle(P self, void *)
{
    using views::invoke;
    views::init(self, 1014, 0x52cad0);
    *gameAbi::slot(gameSlot::script) = 0;
    at<P>(self, 0x109) = nullptr;
    at<int>(self, 12) = 0;
    P image = game<P(__cdecl *)(P,P)>(gameEntry::loadPanelArt)(game<P>(0x53fb00), game<P>(0x53faf8));
    at<P>(self, 0x101) = image;
    self[0x116] = !image;
    if (!image) return self;
    actionIcons::keyed(image);
    at<Pixel>(image, 0xd4) = actionIcons::rgb(image, 252, 0, 252);
    P palette = *game<P *>(0x53e860);
    at<P>(self, 0x105) = at<P>(image, 0x68) = palette;
    at<P>(self, 0x109) = invoke<P>(gameEntry::findBitmapFont, gameAbi::slot(gameSlot::resources), 30008);
    invoke(gameEntry::customizeDialog, self, image, 0, palette, 8, 16, 0, 0, 640, 480);
    self[0x10d] = 0;
    invoke(0x4716de, self);
    return self;
}

extern "C" void __fastcall CloseVideoPuzzle(P self, void *)
{
    puzzle::beginClose(self, 0x52cad0);
    views::invoke(0x4da4b2, gameAbi::slot(gameSlot::resources), at<P>(self, 0x109));
    puzzle::dispose(at<P>(self, 0x101));
    P playback = gameAbi::slot(gameSlot::script);
    if (*playback) {
        if (playback[15]) *playback = 0;
        else views::invoke(0x454269, playback);
    }
    views::invoke(0x4c21e5, self);
}

extern "C" void __fastcall ChooseVideoChapter(P self, void *)
{
    using views::invoke;
    P list = invoke<P>(gameEntry::dialogItem, self, 2501);
    if (!list) return;
    int row = invoke<int>(gameEntry::currentSelection, list);
    if (row < 0 || row >= invoke<int>(0x4e54fe, list)) return;
    unsigned index = invoke<unsigned>(0x4e5370, list, row);
    if (index >= 25) return;
    P entry = game<P>(0x53fac0) + index * 2;
    if (*entry == 255) return;
    invoke(gameEntry::loadGameChapter, gameAbi::slot(gameSlot::chapter), int(static_cast<signed char>(*entry)), int(entry[1]), 1);
    bool large = at<int>(at<P>(puzzle::manager(), 0x1c), 12) == 600;
    P caption = at<P>(gameAbi::slot(gameSlot::rootView), 0xc4);
    CaptionMove(caption, nullptr, large ? 110 : 30, large ? 440 : 380, 580, 80);
    invoke(0x49b831, caption, 0, 0, 0);
    caption[0x127] = 5;
    *game<P>(0x5679ff) = 1;
    invoke(gameEntry::endDialog, self, 0);
}

namespace views
{
static void centerDialog(P self)
{
    P screen = at<P>(puzzle::manager(), 0x1c);
    int width = abs(at<int>(self, 0x1c) - at<int>(self, 0x14)) + 1;
    int height = abs(at<int>(self, 0x20) - at<int>(self, 0x18)) + 1;
    using Position = gameAbi::Method<void,int,int>;
    at<Position>(at<P>(self, 0), 0xbc)(self, (at<int>(screen, 8) - width) / 2,
                                        (at<int>(screen, 12) - height) / 2);
}
}

extern "C" void __fastcall ListVideoChapters(P self, void *)
{
    using views::invoke;
    views::centerDialog(self);
    P list = invoke<P>(gameEntry::dialogItem, self, 2501);
    for (int i = 0; i < 25; ++i) {
        if (!game<P>(0x5689dc)[i]) continue;
        char label[52]{};
        invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), 6000 + i, label, 50);
        invoke(gameEntry::addListRow, list, label, i);
    }
    invoke(0x471aa7, self);
    invoke(0x4e5ead, list);
    at<int>(list, 0x94) = 23;
    invoke(0x4c801f, puzzle::manager(), self, 0, 400);
}
