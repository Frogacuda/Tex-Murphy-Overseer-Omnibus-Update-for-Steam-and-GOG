namespace movieDialog
{
using views::invoke;
using views::dispatch;

static P sharedClip() { return game<P>(0x564dd0); }

extern "C" void __cdecl InitSharedClip()
{
    invoke(0x435f80, sharedClip(), 0, nullptr, nullptr, 0, 0, -1, -1, 0, 0);
}

extern "C" void __cdecl SetupSharedClip()
{
    InitSharedClip();
    game<void(__cdecl *)()>(0x45c5d6)();
}

extern "C" P __fastcall InitMovieDialog(P dialog, void *)
{
    invoke(gameEntry::initGameDialog, dialog, 1018, 0, 0);
    invoke(0x48d9d0, dialog + 0x105);
    at<P>(dialog, 0) = game<P>(0x52c4f8);
    at<int>(dialog, 0x2be) = 0;
    at<int>(dialog, 0x101) = 0;
    memset(dialog + 0x1ba, 0, 0x29a - 0x1ba);
    at<int>(dialog, 0x282) = 1;
    at<int>(dialog, 0x2a2) = at<int>(dialog, 0x2a6) = 0;
    return dialog;
}

extern "C" void __fastcall RunDialogClip(P dialog, void *)
{
    at<int>(dialog, 0x27a) = 0;
    invoke(0x48e66e, dialog + 0x105, 0);
    dispatch(dialog, 0xbc, -1, -1);
    dispatch(dialog, 0xc0, 0, 0, 1);
    invoke(0x4c80db, gameAbi::slot(gameSlot::windows), 80, 0x200, dialog);
    dispatch(dialog, 0xa8, 0);
    at<int>(dialog, 0x2be) = 0;
}

extern "C" void __fastcall MovieSystemKey(P dialog, void *, int key, unsigned flags)
{
    if (key == VK_F4 && (flags & (1u << 29))) {
        at<int>(dialog, 0x2be) = 3;
        dispatch(dialog, 0x10);
    }
}

extern "C" void __fastcall EndDialogClip(P dialog, void *)
{
    at<int>(dialog, 0x282) = 1;
    ClipPause(sharedClip(), nullptr, 0);
    ClipClose(sharedClip());
}

extern "C" int __cdecl CloseSceneMovie(int restore)
{
    unsigned flags = (gameAbi::slot(gameSlot::settings))[0x1d4];
    if ((flags & 0x81) != 1) return 0;
    int closed = ClipClose(sharedClip());
    at<int>(gameAbi::slot(gameSlot::windows), 8) = 0;
    if (closed && restore) {
        P splash = gameAbi::slot(gameSlot::rootView);
        invoke(gameEntry::showChapterArtwork, splash, 0);
        dispatch(splash, 0x74, 1);
    }
    return closed;
}
}

extern "C" void __fastcall DismissMovieDialog(P dialog, void *)
{
    P settings = gameAbi::slot(gameSlot::settings);
    if (at<int>(dialog, 0x2be) != 1 || !(settings[0x1d4] & 1))
        ClipPause(movieDialog::sharedClip(), nullptr, 0);
    at<int>(dialog, 0x282) = at<int>(dialog, 0x27a) = 1;
    views::invoke(gameEntry::killTimer, puzzle::manager(), 0x200, dialog);
    if (settings[0x1d6] & 0x10) {
        controlPaint::Paint paint(nullptr);
        if (P canvas = paint.canvas) {
            at<int>(canvas, 0x90) = *game<int *>(0x594058);
            at<int>(canvas, 0x58) = 1;
            Backdrop(canvas, nullptr, 0, 0, 800, 600);
        }
    }
    views::invoke(gameEntry::endDialog, dialog, 0);
}

extern "C" int __cdecl ShowSceneMovie(int first, int second, int third, int fourth,
                                     int fifth, int sixth, int seventh)
{
    P storage = views::allocate(0x2c2);
    if (!storage) return 0;
    P dialog = movieDialog::InitMovieDialog(storage, nullptr);
    views::invoke(0x45dc94, dialog, second, first, third, fourth, fifth, sixth, seventh);
    int result = at<int>(dialog, 0x2be) == 3;
    views::dispatch(dialog, 0x9c, 1);
    return result;
}

extern "C" int __fastcall PlayFilmSequence(P self,void *,char *path,int option,int start,int flags)
{
    using views::invoke;
    if (!path || !game<int(__cdecl *)(char *,int)>(0x45ba54)(path,1)) return 0;
    at<int>(self,0x18) = 1;
    invoke(gameEntry::hidePointerView,puzzle::cursor(),1);
    // The table stores the IEEE bits of each caption scale and a signed offset.
    struct Timing { const char *suffix; unsigned scale; int offset; };
    unsigned scale = 0x3f6e147b;
    int offset = 0;
    size_t length = strlen(path);
    if (length>=7) {
        const Timing *timings = game<const Timing *>(0x540960);
        for (unsigned i=0;i<64;++i) {
            if (strcmp(timings[i].suffix,path+length-7)) continue;
            scale = timings[i].scale;
            offset = timings[i].offset;
            break;
        }
    }
    if (P objects = gameAbi::slot(gameSlot::mixer)) {
        invoke(0x4f28c4,objects);
        invoke(0x4f2a1c,objects);
    }
    using Song = int(__cdecl *)();
    bool resume = !game<Song>(0x4151e8)();
    if (resume) game<Song>(0x415149)();
    int result = 0;
    if (at<int>(self,0x10)) {
        invoke(gameEntry::closeMovie,self,0);
        result = ShowSceneMovie(reinterpret_cast<int>(path),6,option,start,scale,flags,offset);
        game<void(__cdecl *)(P,P)>(0x4ad590)(at<P>(gameAbi::slot(gameSlot::video),0x1a9e),
                                             at<P>(at<P>(puzzle::manager(),0x1c),0x44));
        if (!*game<P>(0x567735)) invoke(gameEntry::closeMovie,self,0);
    }
    if (resume) {
        game<Song>(0x4151ba)();
        game<Song>(0x4150b5)();
    }
    if (P objects = gameAbi::slot(gameSlot::mixer)) {
        invoke(0x4f29c4,objects);
        invoke(0x4f2904,objects);
    }
    invoke(gameEntry::showGamePointer,puzzle::cursor());
    at<int>(self,0x18) = 0;
    return result;
}

namespace movieDialog {
static void matte(P settings)
{
    controlPaint::Paint paint(nullptr);
    if (P canvas = paint.canvas) {
        at<unsigned>(canvas,0x90) = *game<unsigned *>(settings[0x1d6]&16 ? 0x594004 : 0x594058);
        at<int>(canvas,0x58) = 1;
        Backdrop(canvas,nullptr,0,0,800,600);
    }
}

extern "C" int __cdecl PrepareMovieBackdrop()
{
    matte(gameAbi::slot(gameSlot::settings));
    game<void(__cdecl *)(P,P)>(0x4ad590)(at<P>(gameAbi::slot(gameSlot::video),0x1a9e),
                                         at<P>(at<P>(puzzle::manager(),0x1c),0x44));
    return 1;
}

static void reportOpenFailure()
{
    P strings = gameAbi::slot(gameSlot::resources);
    char title[256]{}, message[1024]{};
    invoke(gameEntry::getString,strings,16024,title,256);
    invoke(gameEntry::getString,strings,16025,message,1024);
    invoke(gameEntry::showGamePointer,puzzle::cursor());
    if (P storage = views::allocate(0x115)) {
        P box = invoke<P>(gameEntry::initGameMessage,storage,message,title,2);
        if (box) {
            invoke(0x4e62dd,box);
            puzzle::dispose(box,0x9c);
        }
    }
    invoke(gameEntry::hidePointerView,puzzle::cursor(),1);
}

// Keep the script's logical movie coordinates for dialog interaction.
// The compositor fits decoded video independently of these coordinates.
struct Placement { int x,y,width,height; };
static Placement placement(P settings,bool lowResolution,bool full)
{
    auto r = at<raster::Region>(settings,0x1fc);
    if (r.width()>1 && r.height()>1) {
        auto scale = [lowResolution](int n) { return lowResolution ? n : n*5/4; };
        return {scale(r.left),scale(r.top),scale(r.width()),scale(r.height())};
    }
    if (!lowResolution) {
        if (full) return {40,60,720,480};
        if (settings[0x1d4]&1) return {40,60,720,400};
        return {40,140,720,320};
    }
    if (full) return {0,0,640,480};
    if (!(settings[0x1d4]&1)) return {0,60,640,345};
    if (settings[0x1d5]&1) return {0,48,640,356};
    return {50,48,540,360};
}

static void preparePlayback(P settings,P clip)
{
    int volume = 0;
    if (!at<int>(settings,0x105) && !at<int>(settings,0x21))
        volume = at<int>(settings,0x2d)*at<int>(settings,0x101)/10;
    if (P script = gameAbi::slot(gameSlot::script))
        volume = volume*invoke<int>(0x414380,script)/100;
    ClipVolume(clip,nullptr,volume);
    GetAsyncKeyState(*game<P>(0x567681));
    matte(settings);
}

extern "C" void __fastcall PresentSceneMovie(P dialog,void *,int type,const char *path,
                                             int captions,int options,unsigned scale,int flags,int offset)
{
    if (!path || strnlen_s(path,128)>=128) {
        reportOpenFailure();
        return;
    }
    P settings = gameAbi::slot(gameSlot::settings);
    P manager = puzzle::manager();
    HWND owner = *game<HWND *>(0x53e830);
    at<int>(dialog,0x2ba) = flags;
    if (settings[0x1d4]&32) options = 1;
    if (!(settings[0x1d5]&128)) PrepareMovieBackdrop();
    bool lowResolution = at<int>(at<P>(manager,0x1c),12)==480;
    at<int>(dialog,0x28a) = lowResolution;
    char *name = reinterpret_cast<char *>(dialog+0x1ba);
    memmove(name,path,strlen(path)+1);
    at<int>(dialog,0x101) = type;
    at<unsigned>(dialog,0x29a) = scale;
    at<int>(dialog,0x29e) = offset;
    if (captions) {
        P font = invoke<P>(0x4c6d40,manager);
        invoke(0x48dab4,dialog+0x105,name,type,0,0,font,at<P>(font,0)[9]+2,0);
    }
    bool suspend = (settings[0x1d5]&16)!=0;
    if (suspend) {
        if (*game<int *>(0x53ea04)!=3) invoke(0x4f5804,gameAbi::slot(gameSlot::scene));
        invoke(0x4e6c09,at<P>(manager,0x20),17);
    }
    auto r = placement(settings,lowResolution,flags!=0);
    at<int>(dialog,0x2aa) = r.x;
    at<int>(dialog,0x2ae) = r.y;
    at<int>(dialog,0x2b2) = r.height;
    at<int>(dialog,0x2b6) = r.width;
    P clip = sharedClip();
    if (ClipOpen(clip,nullptr,type,name,owner,r.x,r.y,r.width,r.height,options,flags)) {
        preparePlayback(settings,clip);
        SetFocus(owner);
        ClipRun(clip,nullptr,0);
        at<int>(dialog,0x28e) = 0;
        at<DWORD>(dialog,0x292) = timeGetTime();
        at<int>(dialog,0x282) = 0;
        MovieDialog(dialog);
        at<int>(dialog,0x282) = 1;
        if ((settings[0x1d4]&0x81)!=0x81) ClipClose(clip);
    } else reportOpenFailure();
    if (suspend && !invoke<int>(0x4e6c09,at<P>(manager,0x20),17) && !*game<P>(0x567735))
        invoke(0x4f942d,gameAbi::slot(gameSlot::scene));
    invoke(0x48de01,dialog+0x105);
}
}

namespace movieDialog {
static void pauseLabel(bool show)
{
    char label[256]{};
    invoke(gameEntry::getString,gameAbi::slot(gameSlot::resources),3224,label,256);
    P font = *game<P *>(0x53e860);
    int width = invoke<int>(gameEntry::smoothTextWidth,font,label);
    bool high = at<int>(at<P>(puzzle::manager(),0x1c),12)==600;
    int x = ((high ? int(gameAbi::canvasWidth) : 640)-width)/2;
    int y = high ? 160 : 100;
    controlPaint::Paint paint(nullptr);
    P canvas = paint.canvas;
    at<int>(canvas,0x90) = *game<int *>(0x594058);
    at<int>(canvas,0x58) = 1;
    if (!show) {
        invoke(gameEntry::drawCanvasRectangle,canvas,x,y,x+width,y+20);
        return;
    }
    for (int delta : {1,0}) {
        if (!delta) at<int>(canvas,0x90) = *game<int *>(0x59400c);
        at<int>(canvas,0x4c) = x+delta;
        at<int>(canvas,0x50) = y+delta;
        invoke(0x4b5989,font,canvas,label,0);
    }
}

extern "C" void __fastcall MoviePauseKey(P dialog,void *,int key)
{
    P clip = sharedClip();
    for (int vk : {VK_SPACE,VK_RETURN,VK_ESCAPE}) GetAsyncKeyState(vk);
    int &pending = at<int>(dialog,0x2a2);
    DWORD &last = at<DWORD>(dialog,0x292);
    if (at<int>(clip,0x88)==3) {
        if (pending || (unsigned(key)<256 && toupper(key)==*game<P>(0x567681))) return;
        pauseLabel(false);
        ClipRun(clip,nullptr,0);
        last = timeGetTime();
    } else if (key==-5) {
        ClipPause(clip,nullptr,0);
        pending = 3;
        at<DWORD>(dialog,0x28e) += timeGetTime()-last;
    }
}

extern "C" void __fastcall ReopenDialogFilm(P dialog,void *)
{
    P splash = gameAbi::slot(gameSlot::rootView);
    int menu = *game<P>(0x567735) ? at<int>(at<P>(splash,0xac),0x90) : 0;
    if (menu==5 || menu==6) {
        dispatch(dialog,0x10);
        at<int>(dialog,0x2be) = 3;
    } else {
        P clip = sharedClip();
        if (!ClipReopen(clip)) return;
        preparePlayback(gameAbi::slot(gameSlot::settings),clip);
        at<int>(splash,0xa8) = 0;
        at<int>(dialog,0x296) = 30;
    }
    at<int>(dialog,0x282) = 0;
}

static bool skipPrologue(P dialog,P clip)
{
    int &skipped = at<int>(dialog,0x2a6);
    const char *path = reinterpret_cast<char *>(dialog+0x1ba);
    const char *name = strrchr(path,'\\');
    name = name ? name+1 : path;
    if (skipped || strcmp(name,"C01.022")) return false;
    skipped = 1;
    int options = at<int>(gameAbi::slot(gameSlot::settings),0x1d4);
    constexpr int target = 42520;
    if (options&16 || (options&8 && ClipFrame(clip,nullptr,0)<1217)) {
        ClipPause(clip,nullptr,0);
    } else {
        if (options&12) return false;
        int time = ClipTime(clip,nullptr,0);
        if (time<0 || time>=target) return false;
    }
    if (!ClipPlayAt(clip,nullptr,target,0)) return false;
    at<DWORD>(dialog,0x292) = timeGetTime();
    at<DWORD>(dialog,0x28e) = 130360;
    return true;
}

// The dialog timer handles input and menu transitions only. Caption timing
// follows the player clock, including after a pause or a chapter seek.
extern "C" void __fastcall TickDialogFilm(P dialog,void *,int event)
{
    int &busy = at<int>(dialog,0x282);
    if (event!=0x200 || busy) return;
    busy = 1;
    P clip = sharedClip();
    int &delay = at<int>(dialog,0x296);
    int &pending = at<int>(dialog,0x2a2);
    DWORD &elapsed = at<DWORD>(dialog,0x28e), &last = at<DWORD>(dialog,0x292);
    int state = at<int>(clip,0x88);
    if (delay) {
        if (!at<int>(gameAbi::slot(gameSlot::scene),0x10c) && !--delay) {
            PrepareMovieBackdrop();
            ClipWindow(clip,nullptr,0);
            ClipRun(clip,nullptr,0);
            elapsed = 0;
            last = timeGetTime();
        }
    } else if (pending>0) {
        pauseLabel(true);
        --pending;
    } else if (!at<int>(dialog,0x27a) && (state==2 || state==3)) {
        if (state==2) {
            DWORD now = timeGetTime();
            elapsed += now-last;
            last = now;
        }
        auto down = [](int key) { return (GetAsyncKeyState(key)&0x8000)!=0; };
        int &result = at<int>(dialog,0x2be);
        if (ClipDone(clip)) {
            result = 1;
            dispatch(dialog,0x10);
        } else if (elapsed>300 && !down(VK_CONTROL)) {
            if (down(VK_ESCAPE)) {
                dispatch(dialog,0x10);
                result = 2;
            } else if (down(VK_SPACE)) {
                if (!skipPrologue(dialog,clip)) {
                    dispatch(dialog,0x10);
                    result = 2;
                }
            } else if (down(VK_RETURN)) {
                dispatch(dialog,0x10);
                result = 3;
            } else if (down(*game<P>(0x567681))) dispatch(dialog,0x30,-5);
        }
    }
    busy = 0;
}
}

extern "C" void __cdecl PlayStudioLogo()
{
    P player = gameAbi::slot(gameSlot::movies);
    at<int>(player,0x14) = 0;
    char path[128]{};
    LocalDataPath(path,nullptr,0);
    if (strcat_s(path,"AcceLogo.VOB") || GetFileAttributesA(path)==INVALID_FILE_ATTRIBUTES) return;
    PlayFilmSequence(player,nullptr,path,0,0,1);
    views::invoke(gameEntry::closeMovie,player,0);
}
