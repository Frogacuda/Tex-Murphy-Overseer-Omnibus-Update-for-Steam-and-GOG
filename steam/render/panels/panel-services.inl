extern "C" void __cdecl ShowConfiguration()
{
    alignas(4) unsigned char owner[0x78]{};
    InitConfigurationMenu(owner, nullptr, 1);
    if (!owner[0x74]) {
        P screen = at<P>(gameAbi::slot(gameSlot::windows), 0x1c);
        game<void(__cdecl *)(P, P)>(0x4ad590)(
            at<P>(gameAbi::slot(gameSlot::video), 0x1a9e), at<P>(screen, 0x44));
        MenuSession(owner);
    }
    views::invoke(0x443fa0, owner);
}

extern "C" int __fastcall ShowItemDetails(P dialog, void *, int item, int a, int b,
                                         int c, int d, int e, unsigned char mask)
{
    at<int>(dialog, 0x25a) = *game<int *>(0x564a50) = item;
    at<int>(dialog, 0x25e) = a;
    at<int>(dialog, 0x262) = b;
    at<int>(dialog, 0x266) = c;
    at<int>(dialog, 0x26a) = d;
    at<int>(dialog, 0x26e) = e;
    dialog[0x27a] = mask;
    at<int>(dialog, 0x293) = 0;
    ExamineModal(dialog);
    return 0;
}

extern "C" void __fastcall PanelFunctionKey(P panel, void *, int key)
{
    if (key == VK_F1) views::dispatch(panel, 0x14);
    else if (key == VK_F4) game<void(__cdecl *)()>(gameEntry::showHintPrompt)();
    else views::invoke(0x4bf3d2, panel, key);
}

extern "C" void __fastcall CheckTravelUnlock(P, void *)
{
    if (*game<P>(0x567c89) && *game<P>(0x567c87) && !(*game<P>(0x5686e6) & 2)) {
        views::invoke(0x44692f, game<P>(gameSlot::profile), 59, 1);
        views::invoke(gameEntry::refreshTravelView, *game<P *>(0x53b118), 0, -1);
    }
}

extern "C" unsigned *__fastcall SetSurfaceColor(P surface, void *, unsigned *result,
                                                unsigned red, unsigned green, unsigned blue)
{
    // Match the key comparison used by the packed surface blitter.
    unsigned color = ((red & 0xfc) << 16) | ((green & 0xff) << 8) | (blue & 0xfc);
    if (at<int>(surface, 0xc8)) color <<= 8;
    at<unsigned>(surface, 0x90) = color;
    *result = color;
    return result;
}

extern "C" void __fastcall LoadPanelRange(P panel, void *, P path, const char *format,
                                         int count, int first)
{
    P reader = gameAbi::slot(gameSlot::packReader);
    char *archive = views::invoke<char *>(gameEntry::openGameArchive, reader, path, 0);
    if (!archive) return;
    for (int i = 0; i < count; ++i) {
        char name[64];
        int length = std::snprintf(name, sizeof name, format, first + i);
        if (length >= 0 && length < int(sizeof name))
            LoadPanelCue(panel, nullptr, archive, name, first + i);
    }
    views::invoke(gameEntry::closeStream, reader, archive);
}

static P configurationPage(P owner, unsigned tab)
{
    constexpr unsigned sizes[] = {0x111, 0x161, 0x1f7, 0x10d, 0x10d};
    if (tab >= 5) return nullptr;
    P storage = views::allocate(sizes[tab]);
    if (!storage) return nullptr;
    P canvas = at<P>(owner, 0);
    switch (tab) {
    case 0: return InitConfigurationDialog(storage, nullptr, owner, canvas);
    case 1: return galleryPalette::InitializeConfigGallery(storage, nullptr, reinterpret_cast<int>(owner), canvas);
    case 2: return InitBindingDialog(storage, nullptr, owner, canvas);
    case 3: return InitProfileMenu(storage, nullptr, reinterpret_cast<int>(owner), canvas);
    default:
        int id = at<int>(gameAbi::slot(gameSlot::settings), 0x1cc) ? 0x3ff : 0x41f;
        return InitImageMenu(storage, nullptr, reinterpret_cast<int>(owner), canvas, id);
    }
}

static void runConfigurationPages(P owner)
{
    int &finished = at<int>(owner, 0x30);
    int &tab = at<int>(owner, 0x20);
    finished = 0;
    while (!finished) {
        P page = configurationPage(owner, tab);
        if (!page) break;
        FilmMenuModal(page);
        views::dispatch(page, 0x9c, 1);
        if (!finished) tab = at<int>(owner, 0x24);
    }
    RestoreCanvasArea(owner, nullptr);
}

extern "C" int __cdecl ShowHintPrompt()
{
    using views::invoke;
    alignas(4) unsigned char dialog[0x3bc]{};
    invoke(0x40da3f, dialog);
    *game<int *>(0x569636) = 1;
    if (P movie = gameAbi::slot(gameSlot::movies)) invoke(gameEntry::closeMovie, movie, 0);
    auto prompt = [](int id, int buttons) {
        char title[80]{}, text[400]{};
        P resources = gameAbi::slot(gameSlot::resources);
        views::invoke(gameEntry::getString, resources, 84, title, 80);
        views::invoke(gameEntry::getString, resources, id, text, 400);
        return WindowMessageDialog(at<P>(puzzle::manager(), 4), nullptr, text, title, buttons);
    };
    int result = 0;
    int &enabled = at<int>(gameAbi::slot(gameSlot::settings), 0x16d);
    bool cancelled = false;
    if (*game<P>(0x567691) == 1) {
        cancelled = prompt(86, 4) != IDYES;
        if (!cancelled) {
            *game<P>(0x567691) = *game<P>(0x5677f8) = 0;
            invoke(0x491c7f, game<P>(gameSlot::profile));
            enabled = 1;
        }
    }
    if (!cancelled) {
        if (!enabled) prompt(85, 2);
        else if (!at<int>(dialog, 0x225)) {
            FilmMenuModal(dialog);
            result = 1;
        }
    }
    invoke(0x40dce9, dialog);
    return result;
}

namespace drivePage
{
static P control(P page, int id)
{
    return views::invoke<P>(gameEntry::dialogItem, page, id);
}

static void setLabel(P field, char letter)
{
    char text[] = {letter, ':', 0};
    views::dispatch(field, 0xc8, text, 0);
}

extern "C" void __fastcall FillDriveLabels(P page, void *)
{
    P screen = at<P>(puzzle::manager(), 0x1c);
    int width = abs(at<int>(page, 0x1c) - at<int>(page, 0x14)) + 1;
    int height = abs(at<int>(page, 0x20) - at<int>(page, 0x18)) + 1;
    views::dispatch(page, 0xbc, (at<int>(screen, 8) - width) / 2,
                               (at<int>(screen, 12) - height) / 2);
    P settings = config();
    int count = 0;
    for (; count < 8; ++count) {
        P field = control(page, 0xb04 + count);
        if (!field || (field[0x2c] & 8)) break;
        setLabel(field, settings[0x1c0 + count]);
    }
    at<int>(settings, 0x1c8) = count;
}

extern "C" void __fastcall DrivePageCommand(P page, void *, P sender, int)
{
    P settings = config();
    int id = at<int>(sender, 0x24);
    if (id == IDOK || id == IDCANCEL) {
        if (id == IDOK) {
            int count = at<int>(settings, 0x1c8);
            for (int i = 0; i < count && i < 8; ++i) {
                P field = control(page, 0xb04 + i);
                if (!field) break;
                if (P text = views::dispatch<P>(field, 0xcc))
                    settings[0x1c0 + i] = *text;
            }
        }
        MenuFinish(at<P>(page, 0x109), nullptr, id == IDCANCEL);
        views::invoke(gameEntry::endDialog, page, 0);
        return;
    }
    if (id == 9) {
        views::dispatch(page, 0x14);
        return;
    }
    bool next = id >= 0xaf0 && id <= 0xaf4;
    if (!next && (id < 0xafa || id > 0xafe)) return;
    P field = control(page, id + (next ? 20 : 10));
    if (!field) return;
    P letters = settings + 0x1a5;
    int size = int(strnlen(reinterpret_cast<char *>(letters), 27));
    P text = views::dispatch<P>(field, 0xcc);
    if (!size || !text) return;
    P current = static_cast<P>(memchr(letters, *text, size));
    int slot = current ? (int(current - letters) + (next ? 1 : size - 1)) % size : 0;
    setLabel(field, letters[slot]);
}
}

static void applyRoomAudio(P owner, P settings, int oldMode)
{
    using views::invoke;
    bool restart = at<int>(owner, 0x70) != 0;
    if (restart) {
        ShutdownScore();
        InitializeScore();
    }
    P &mixer = gameAbi::slot(gameSlot::mixer);
    int mode = *game<int *>(0x53e9fc);
    if (oldMode != mode) {
        P storage = views::allocate(0x104);
        if (storage) {
            if (mixer) {
                invoke(0x4f1bee, mixer);
                game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(mixer);
            }
            mixer = invoke<P>(0x4f15c0, storage, mode);
        }
    }
    float gain = at<int>(settings, 0x101) / 100.f;
    if (mixer) SoundLevel(mixer, nullptr, at<int>(settings, 0x21) ? 0.f : gain);
    int disabled = at<int>(settings, 0x85);
    if (at<int>(owner, 0x68) != disabled) {
        if (disabled) ShutdownScore();
        else if (!restart) InitializeScore();
    }
    MusicLevel(0);
}

static void applyGameSettings(P owner, int cancel)
{
    using views::invoke;
    P settings = config();
    if (cancel == 1) {
        LoadOptions(settings, nullptr, 0);
        at<int>(owner, 0x30) = 1;
        return;
    }
    if (cancel) return;
    int oldMode = *game<int *>(0x53e9fc);
    P player = game<P>(gameSlot::profile);
    unsigned char keys[20];
    invoke(0x446526, player, keys);
    if (memcmp(keys, owner + 0x4c, sizeof keys)) {
        invoke(0x446e92, player, owner + 0x4c);
        invoke(0x491c7f, player);
    }
    P view = gameAbi::slot(gameSlot::scene);
    int x, y, width, height;
    ViewSize(settings, nullptr, &x, &y, &width, &height);
    invoke(0x4f6de2, view, x, y, height, width);
    invoke(gameEntry::saveGameOptions, settings);
    viewMotion::SetWalkPreset(view, nullptr, at<int>(settings, 0x175));
    *game<int *>(0x53e9f4) = at<int>(settings, 0x17d);
    *game<int *>(0x53e9e4) = at<int>(settings, 0x189);
    *game<int *>(0x53e9e0) = at<int>(settings, 0x185);
    *game<int *>(0x53e9e8) = at<int>(settings, 0x18d);
    *game<int *>(0x53e9fc) = at<int>(settings, 0x191);
    *game<int *>(0x53ea00) = at<int>(settings, 0x109);
    *game<int *>(0x53e9f0) = at<int>(owner, 0x60);
    *game<int *>(0x53e9ec) = at<int>(owner, 0x64);
    if (at<P>(view, 0x114))
        scenePlayback::ViewForwardEvent(view, nullptr, *game<int *>(0x53e9e4),
                                       *game<int *>(0x53e9e0), *game<int *>(0x53e9e8));
    LocalVolumes();
    applyRoomAudio(owner, settings, oldMode);
    if (at<int>(owner, 0x6c)) {
        *game<int *>(0x53ea0c) = at<int>(settings, 0x199);
        if (at<P>(view, 0x11c)) {
            invoke(0x4f5804, view);
            if (invoke<int>(0x4f585a, view)) {
                invoke(gameEntry::storeResumeSlot, player);
                P strings = gameAbi::slot(gameSlot::resources);
                char *title = invoke<char *>(gameEntry::lookupGameString, strings, 16015);
                char *text = invoke<char *>(gameEntry::lookupGameString, strings, 16016);
                WindowMessageDialog(at<P>(puzzle::manager(), 4), nullptr, text, title, 2);
                game<void(__cdecl *)()>(0x461ca7)();
                ExitProcess(UINT(-1));
            }
        }
    }
    at<int>(owner, 0x30) = 1;
}

static void showAdvancedPage(P dialog)
{
    P storage = views::allocate(0x119);
    if (!storage) return;
    P advanced = panelSetup::ConfigIconSetup(storage, nullptr, at<int>(dialog, 0x109), at<P>(dialog, 0x101));
    FilmMenuModal(advanced);
    views::dispatch(advanced, 0x9c, 1);
    views::invoke(gameEntry::endDialog, dialog, 0);
}
