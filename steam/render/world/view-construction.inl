namespace views
{
template<class Result = void, class... Args>
static Result dispatch(P self, unsigned offset, Args... args)
{
    using Method = Result(__thiscall *)(P, Args...);
    return at<Method>(at<P>(self, 0), offset)(self, args...);
}
}

namespace views
{
template<class Result = void, class... Args>
static Result invoke(unsigned address, P self, Args... args)
{
    return game<Result(__thiscall *)(P, Args...)>(address)(self, args...);
}

static P allocate(unsigned size)
{
    return game<P(__cdecl *)(unsigned)>(0x424b65)(size);
}

static void init(P self, int id, unsigned table)
{
    invoke<P>(gameEntry::initGameDialog, self, id, P{}, P{});
    at<P>(self, 0) = game<P>(table);
}

static void sizeToParent(P self)
{
    P parent = at<P>(gameAbi::slot(gameSlot::windows), 4);
    invoke(gameEntry::windowSize, self, at<int>(parent, 0x1c), at<int>(parent, 0x20), 1);
}

static P menu(P self, int selection, P canvas, int id, unsigned table)
{
    init(self, id, table);
    at<int>(self, 0x109) = selection;
    P font = at<P>(self, 0x105) = *game<P *>(0x53e860);
    at<int>(self, 12) = 0;
    at<P>(self, 0x101) = canvas;

    // Resolve the transparent magenta key in the canvas pixel format.
    using MapColor = unsigned *(__thiscall *)(P, unsigned *, int, int, int);
    unsigned key;
    auto map = at<MapColor>(at<P>(canvas, 0), 0x28);
    at<unsigned>(canvas, 0xd4) = *map(canvas, &key, 252, 0, 252);
    auto &flags = at<unsigned short>(canvas, 0x5e);
    flags |= 8;
    invoke<int>(gameEntry::selectCanvasRaster, canvas, (flags >> 4) & 15, -1);
    invoke(gameEntry::customizeDialog, self, canvas, 0, font, 8, 16, 0, 0, 640, 480);
    return self;
}

static P indexed(P self)
{
    at<P>(self, 0) = game<P>(0x52e3d8);
    at<P>(self, 0x88) = nullptr;
    invoke<int>(gameEntry::selectCanvasRaster, self, 0, -1);
    return self;
}
}

extern "C" P __fastcall InitDialog1010(P self, void *, int)
{
    views::init(self, 1010, 0x52af38);
    views::invoke(gameEntry::setRestore, self);
    at<int>(self, 0x10d) = -1;
    return self;
}

extern "C" P __fastcall InitDialog1009(P self, void *, int)
{
    views::init(self, 1009, 0x52b018);
    views::invoke(gameEntry::setRestore, self);
    at<int>(self, 0x105) = -1;
    return self;
}

extern "C" P __fastcall InitFixedDialog(P self, void *)
{
    views::init(self, 1002, 0x52d2b8);
    views::invoke(0x4c4cb4, self);
    return self;
}

extern "C" P __fastcall InitHelpView(P self, void *, P, int, P text, P heading)
{
    views::init(self, 1008, 0x52b0f8);
    views::invoke(gameEntry::setRestore, self);
    at<unsigned>(self, 0x112) = 0;
    self[0x111] = 0;
    at<P>(self, 0x109) = heading;
    at<P>(self, 0x10d) = text;
    at<P>(self, 0x11a) = views::invoke<P>(gameEntry::readSmoothFont, gameAbi::slot(gameSlot::resources),
                                        game<P>(0x53af8c), game<P>(0x53af80));
    return self;
}

extern "C" P __fastcall InitOptionsView(P self, void *)
{
    views::init(self, 1005, 0x52b4a8);
    views::sizeToParent(self);
    views::invoke(0x4c4cb4, self);
    views::invoke(gameEntry::customizeDialog, self, P{}, 1, P{}, 8, 16, 0, 130, 490, -1);
    return self;
}

extern "C" P __fastcall InitFullView(P self, void *)
{
    views::init(self, 1007, 0x52dfe8);
    views::sizeToParent(self);
    views::invoke(gameEntry::customizeDialog, self, P{}, 1, P{}, -1, -1, -1, 1, -1, -1);
    views::invoke(0x4c2350, self, 1);
    return self;
}

extern "C" int __cdecl OpenFullView()
{
    P &window = *game<P *>(0x540ec0);
    if (window) return 0;
    P storage = views::allocate(0x119);
    if (!storage) return 0;
    window = InitFullView(storage, nullptr);
    views::invoke<int>(0x4c36a4, window, 0);
    return 1;
}

extern "C" P __fastcall InitImageMenu(P self, void *, int index, P canvas, int id)
{
    return views::menu(self, index, canvas, id, 0x52a0e0);
}

extern "C" P __fastcall InitProfileMenu(P self, void *, int index, P canvas)
{
    return views::menu(self, index, canvas, 1025, 0x52d398);
}

extern "C" P __fastcall InitIndexedCanvas(P self, void *, int width, int height)
{
    views::invoke<P>(0x4a1668, self, width, height, 1);
    return views::indexed(self);
}

extern "C" P __fastcall InitIndexedCanvasRows(P self, void *, int width, int height, int stride)
{
    views::invoke<P>(0x4a1b32, self, width, height, 1, stride);
    return views::indexed(self);
}

extern "C" P __fastcall NewIndexedCanvas(P, void *, int width, int height)
{
    P storage = views::allocate(250);
    return storage ? InitIndexedCanvas(storage, nullptr, width, height) : nullptr;
}

extern "C" void __fastcall FinishMovieDialog(P self, void *)
{
    at<P>(self, 0) = game<P>(0x52c4f8);
    views::invoke(0x48da96, self + 0x105);
    views::invoke(0x4c21e5, self);
}

extern "C" P __fastcall DeleteDialog(P self, void *, unsigned flags)
{
    views::invoke(0x4c21e5, self);
    if (flags & 1) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(self);
    return self;
}
