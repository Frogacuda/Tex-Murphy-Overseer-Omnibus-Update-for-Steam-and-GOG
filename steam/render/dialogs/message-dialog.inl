extern "C" P __fastcall InitGameDialog(P self, void *, int id, P resources, P parent)
{
    using views::invoke;
    invoke<P>(0x4beab0, self, parent, id, 0);
    at<raster::Region>(self, 0x9c) = {};
    at<raster::Region>(self, 0xac) = {};
    at<P>(self, 0) = game<P>(0x52e428);
    P manager = puzzle::manager();
    at<P>(self, 0xd1) = invoke<P>(0x4c832d, manager);
    at<int>(self, 0xd5) = 1;
    at<P>(self, 0xd9) = invoke<P>(0x4c6d40, manager);
    at<int>(self, 0xe1) = *game<int *>(0x55ea98);
    at<int>(self, 0xe5) = *game<int *>(0x55ea9c);
    at<int>(self, 0xe9) = at<int>(self, 0xed) = -1;
    at<int>(self, 0xf1) = at<int>(self, 0xf5) = 0;
    at<int>(self, 0xf9) = 5;
    at<int>(self, 12) = 1;
    at<int>(self, 0x84) = at<int>(self, 0x98) = at<int>(self, 0x90) = 0;
    at<P>(self, 0x94) = resources ? resources : gameAbi::slot(gameSlot::resources);
    at<int>(self, 0x8c) = id;
    at<int>(self, 0x88) = -1;
    at<int>(self, 0xbc) = 0;
    self[0xcc] = 0;
    invoke(0x4c7ecb, manager, P{});
    return self;
}

extern "C" P __fastcall InitGameMessage(P self, void *, const char *text, const char *title, int id)
{
    InitGameDialog(self, nullptr, id, nullptr, nullptr);
    at<P>(self, 0) = game<P>(0x52eb50);
    auto copy = [](const char *s) -> P {
        if (!s) return nullptr;
        size_t bytes = strlen(s) + 1;
        P buffer = views::allocate(bytes);
        if (buffer) memcpy(buffer, s, bytes);
        return buffer;
    };
    at<P>(self, 0x101) = copy(text);
    at<P>(self, 0x105) = copy(title);
    at<int>(self, 0x111) = -1;
    return self;
}

extern "C" void __fastcall LayoutGameMessage(P self, void *)
{
    using views::invoke;
    using views::dispatch;
    P manager = puzzle::manager();
    if (P label = invoke<P>(gameEntry::dialogItem, self, 0xffff)) {
        if (P title = at<P>(self, 0x105)) dispatch(self, 0xc8, title, 0);
        if (P text = at<P>(self, 0x101)) dispatch(label, 0xc8, text, 0);
        int required = invoke<int>(0x4ea2b5, label, -1);
        P canvas = at<P>(manager, 0x1c);
        if ((*at<P *>(canvas, 0x68))[9] < required - 1)
            at<int>(label, 0x2c) |= 0x10;
        auto &box = at<raster::Region>(label, 0x14);
        int extra = required - (abs(box.bottom - box.top) + 1);
        if (extra > 0) {
            auto &dialog = at<raster::Region>(self, 0x14);
            dispatch(label, 0xc0, box.right, box.top + required, 1);
            dispatch(self, 0xc0, dialog.right, dialog.bottom + extra, 1);
            dispatch(self, 0xbc, dialog.left, dialog.top - extra / 2);
            for (int id : {IDOK, IDYES, IDNO, IDCANCEL}) {
                if (P button = invoke<P>(gameEntry::dialogItem, self, id))
                    dispatch(button, 0xbc, at<int>(button, 0x14), at<int>(button, 0x18) + extra);
            }
        }
    }
    if (at<int>(self, 0x111) > 0) invoke(0x4c80db, manager, 1000, 0, self);
}
