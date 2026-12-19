extern "C" P __fastcall InitBindingDialog(P self, void *, P owner, P image)
{
    views::init(self, 1024, 0x52c338);
    at<P>(self, 0x101) = owner;
    P palette = *game<P *>(0x53e860);
    at<P>(self, 0x109) = palette;
    at<int>(self, 0x1ef) = -1;
    at<int>(self, 12) = 0;
    at<P>(self, 0x105) = image;
    at<Pixel>(image, 0xd4) = actionIcons::rgb(image, 252, 0, 252);
    image[0x5e] |= 8;
    SelectCanvasRaster(image, nullptr, image[0x5e] >> 4, -1);
    memset(self + 0x10d, 255, 3);
    self[0x110] = 72;
    self[0x111] = self[0x112] = 48;
    views::invoke(gameEntry::customizeDialog, self, image, 0, palette, 8, 16, 0, 0, 640, 480);
    return self;
}

extern "C" void __fastcall PopulateBindings(P self, void *)
{
    views::centerDialog(self);
    memset(bindings::row(self, 0), 0, 20 * 11);
    at<int>(self, 0x1f3) = 17;
    for (int i = 0; i < 17; ++i) {
        P entry = bindings::row(self, i);
        P control = views::invoke<P>(gameEntry::dialogItem, self, game<int *>(0x53da60)[i]);
        at<P>(entry, 0) = control;
        views::invoke(0x4c11eb, control);
        at<int>(entry, 4) = bindings::keys(self)[i];
        views::invoke(0x459aeb, self, entry);
    }
    views::invoke(0x4596ff, self);
}

extern "C" void __fastcall PickBinding(P self, void *, int x, int y)
{
    P owner = at<P>(self, 0x101);
    if (views::invoke<int>(0x4445a3, owner, x, y) >= 0) {
        if (views::invoke<int>(0x459b49, self)) at<int>(owner, 0x24) = at<int>(owner, 0x20);
        else views::invoke(gameEntry::endDialog, self, 0);
        return;
    }
    int selected = -1;
    for (int i = 0; i < at<int>(self, 0x1f3); ++i) {
        P control = at<P>(bindings::row(self, i), 0);
        if (control[0x2c] & 8) continue;
        if (buttonInput::inside(at<raster::Region>(control, 0x14), x, y)) {
            if (i != at<int>(self, 0x1ef)) selected = i;
            break;
        }
    }
    views::invoke(0x45a682, self, selected);
}
