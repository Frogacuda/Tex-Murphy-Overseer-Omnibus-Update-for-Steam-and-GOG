// These script cues run without a movie. The shared caption reader consumes
// a 32-byte header and variable-length records, with no alignment padding.
namespace scriptCaptions {
P &storage() { return *game<P *>(0x53d878); }
P &next() { return *game<P *>(0x564b30); }
int &lastTick() { return *game<int *>(0x53d87c); }
}

extern "C" void __fastcall AppendScriptCaption(P self, void *)
{
    using namespace scriptCaptions;
    P &pc = at<P>(self, 0x14);
    int speaker = pc[0];
    int tick = at<unsigned short>(pc, 1);
    auto text = at<const char *>(self, 0x10) + at<unsigned short>(pc, 3);
    pc += 5;
    // The language is fixed for the session, including the shared buffer lifetime.
    const int capacity = translation::active() ? 65536 : 2048;
    text = translation::line(at<P>(self,0x10),text,480);
    if (!storage()) {
        storage() = views::allocate(capacity);
        if (!storage()) return;
        memset(storage(), 0, capacity);
        at<int>(storage(), 4) = 16;
        next() = storage() + 32;
    }
    P record = next();
    auto remaining = storage() + capacity - record;
    if (remaining <= 20) return;
    size_t length = strnlen(text, remaining - 20);
    if (length >= size_t(remaining - 20)) return;
    int size = 21 + int(length);
    at<int>(record, 0) = size;
    at<int>(record, 4) = tick;
    at<int>(record, 8) = tick + 10;
    at<int>(record, 12) = speaker;
    at<int>(record, 16) = 1;
    memcpy(record + 20, text, length + 1);
    next() += size;
    if (tick > lastTick()) lastTick() = tick;
    ++at<int>(storage(), 12);
}

extern "C" P __fastcall InitCaptionList(P self, void *)
{
    using views::invoke;
    P manager = puzzle::manager();
    at<raster::Region>(self, 0x14) = {};
    at<P>(self, 0) = game<P>(0x52a000);
    at<int>(self, 12) = 0;
    invoke(0x4bec1f, self, 0, 0, 640, 480, gameView::windows(manager).root, -1, 0);
    at<P>(self, 0) = game<P>(0x52c068);
    P screen = gameView::windows(manager).screen;
    P list = views::allocate(0xe4);
    at<P>(self, 0x84) = list;
    if (list) {
        invoke(gameEntry::initListControl, list, (at<int>(screen, 8) - 400) / 2, (at<int>(screen, 12) - 150) / 2,
               400, 150, self, 2501, 0);
        gameUI::setOwnerDraw(list);
        struct Colors { unsigned char rgb[48]; };
        auto colors = at<Colors>(list, 0x50);
        memset(colors.rgb, 0, 3);
        invoke(0x4c0e1f, list, colors);
        views::dispatch(list, 0xa4);
    }
    return self;
}

extern "C" void __fastcall PlayScriptCaptions(P self, void *)
{
    using namespace scriptCaptions;
    using views::invoke;
    at<P>(self, 0x14) += 7;
    if (!storage()) return;
    alignas(4) unsigned char window[0x88] = {};

    InitCaptionList(window, nullptr);
    if (!at<P>(window, 0x84)) {
        invoke(0x45122f, window);
        game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(storage());
        storage() = next() = nullptr;
        return;
    }
    P canvas = invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), P{});
    P seq = game<P>(0x564a78);
    at<int>(seq, 0) = 1;
    at<P>(seq, 4) = storage();
    at<P>(seq, 0x90) = storage() + 32;
    at<int>(seq, 0x98) = at<int>(storage(), 12);
    at<int>(seq, 0xa5) = 0;
    at<P>(seq, 0xb1) = *game<P *>(0x594054);
    at<int>(seq, 0x88) = at<int>(seq, 0x9c) = -1;
    at<int>(seq, 0x94) = 0;
    at<int>(seq, 0x8c) = 1;
    P view = at<P>(window, 0x84);
    at<P>(seq, 0xa0) = view;
    at<int>(view, 0x94) = (*at<P *>(canvas, 0x68))[9] + 2;
    seq[0xa4] = 0;
    invoke(gameEntry::finishWindowPaint, puzzle::manager());

    auto wait = game<void(__cdecl *)(int, int)>(gameEntry::waitPuzzleInput);
    for (int tick = 0; tick <= lastTick(); ++tick) {
        invoke(0x48e66e, seq, tick);
        wait(100, 1);
    }
    wait(9000, 3);
    game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(storage());
    storage() = next() = nullptr;
    invoke(0x45122f, window);
}
