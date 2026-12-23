extern "C" P __fastcall LookupGameString(P self, void *, int id)
{
    if (!at<int>(self, 8)) return nullptr;
    // Callers borrow strings across nested lookups. Each resource owns 16 slots.
    int &next = at<int>(self, 0xcc);
    next = (next + 1) & 15;
    P &slot = at<P>(self, 0x8c + next * 4);
    if (slot) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(slot);
    slot = nullptr;
    char buffer[512];
    int size = LoadStringA(at<HINSTANCE>(self, 0), id, buffer, sizeof buffer);
    if (size <= 0) return game<P>(0x55eae8);
    translation::resource(id,buffer,sizeof buffer);
    size = int(strlen(buffer));
    slot = views::allocate(size + 1);
    if (!slot) return game<P>(0x55eae8);
    memcpy(slot, buffer, size + 1);
    return slot;
}

extern "C" void __fastcall OpenDialogHelp(P self, void *)
{
    P child = views::allocate(0x84);
    if (!child) return;
    at<raster::Region>(child, 0x14) = {};
    at<P>(child, 0) = game<P>(0x52a000);
    at<int>(child, 12) = 0;
    views::invoke(0x4bec1f, child, 0, 0, 1, 1, self, 9, 0);
    views::dispatch(self, 0x18, child, 100);
    views::dispatch(child, 0x9c, 1);
}

extern "C" void __fastcall InitHelpList(P self, void *)
{
    P control = views::invoke<P>(gameEntry::dialogItem, self, 0x802);
    at<P>(self, 0x101) = control;
    at<int>(control, 0x2c) |= 0x4000;
    P list = views::allocate(8);
    at<P>(self, 0x105) = list;
    if (!list) return;
    views::invoke(0x44cf20, list, control);
    views::invoke(0x44d59a, list);
    views::dispatch(self, 0xc8, at<int>(self, 0x109), 0);
    views::invoke(0x44d120, list, at<int>(self, 0x10d));
}
