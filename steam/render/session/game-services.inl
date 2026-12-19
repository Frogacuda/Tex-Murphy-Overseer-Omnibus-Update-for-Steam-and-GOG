namespace gameServices {
using views::invoke;
static P &service(int address) { return *game<P *>(address); }
static void destroy(int address, int destructor)
{
    P &object=service(address);
    if (!object) return;
    if (destructor) invoke(destructor,object);
    game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(object);
    object=nullptr;
}
extern "C" void __cdecl CloseGameServices()
try {
    using Action=void(__cdecl *)();
    game<Action>(0x42a610)();
    if (P sound=service(gameSlot::mixer)) {
        invoke(0x4f28c4,sound);
        invoke(0x4f2a1c,sound);
    }
    game<Action>(0x415239)();
    if (P &hud=service(gameSlot::rootView)) {
        views::dispatch(hud,0x9c,1);
        hud=nullptr;
    }
    destroy(0x53e858,0x482b9f);
    destroy(gameSlot::chapter,0x46b13f);
    destroy(gameSlot::script,0x4142de);
    destroy(0x53b118,0x425265);
    destroy(0x53f578,0x4672da);
    destroy(0x53afa0,0x421ee8);
    if (P scene=service(gameSlot::scene)) invoke(gameEntry::closeSceneView,scene);
    destroy(gameSlot::renderer,0x501055);
    destroy(gameSlot::scene,0x4f40f2);
    destroy(gameSlot::helpHistory,0x4210f3);
    if (P reader=service(gameSlot::packReader)) {
        if (P file=invoke<P>(gameEntry::openGameArchive,reader,game<P>(0x53f2dc),1)) invoke(0x49f06d,reader,file);
        invoke(0x4a05a7,reader);
    }
    game<Action>(0x44bc63)();
    destroy(gameSlot::defaults,0x469203);
    if (P settings=service(gameSlot::settings)) invoke(gameEntry::saveGameOptions,settings);
    destroy(gameSlot::settings,0x469203);
    destroy(gameSlot::movies,0);
    game<Action>(0x46285d)();
    if (P manager=service(gameSlot::windows)) {
        if (P root=at<P>(manager,4)) views::dispatch(root,0xa8,0);
        destroy(gameSlot::windows,0x4c6b8a);
    }
    destroy(gameSlot::resources,0x4d96e9);
    destroy(gameSlot::packReader,0x49ea0e);
    destroy(gameSlot::video,0x4e68ea);
    destroy(gameSlot::mixer,0x4f1bee);
} OV_FAILURE_VOID

extern "C" P __cdecl OpenGameDisplay(HINSTANCE module,int show,unsigned char mode)
try {
    const char *title="Tex Murphy: Overseer";
    WNDCLASSA wc{};
    wc.style=CS_VREDRAW|CS_HREDRAW|CS_DBLCLKS;
    wc.lpfnWndProc=game<WNDPROC>(0x42b069);
    wc.hInstance=module;
    wc.hIcon=LoadIconA(module,MAKEINTRESOURCEA(20000));
    wc.hCursor=LoadCursorA(nullptr,MAKEINTRESOURCEA(32512));
    wc.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszMenuName=wc.lpszClassName=title;
    RegisterClassA(&wc);
    HWND window=CreateWindowExA(0,title,title,0x800b0000,0,0,1,1,nullptr,nullptr,module,nullptr);
    if (!window) return nullptr;
    *game<HWND *>(0x53e830)=window;
    *game<HINSTANCE *>(0x564f0c)=module;
    int w=*game<int *>(0x564f04)=GetSystemMetrics(SM_CXFULLSCREEN);
    int h=*game<int *>(0x564f08)=GetSystemMetrics(SM_CYFULLSCREEN);
    SetWindowPos(window,nullptr,0,0,w,h,SWP_NOZORDER);
    ShowWindow(window,show);
    UpdateWindow(window);

    // DXGI owns adapter selection. No legacy sound registry or display probes.
    P video=service(gameSlot::video)=invoke<P>(0x4e67a0,views::allocate(0x1ad2));
    auto failed=[&](int message)->P {
        game<int(__cdecl *)(HWND,const char *)>(0x45f4a5)(window,game<char *>(message));
        return nullptr;
    };
    if (!video || Video(video,nullptr,window,nullptr,0,17,1)) return failed(0x53f0d4);
    *game<unsigned *>(0x53ea20)=Caps(video);
    if (game<int(__cdecl *)(unsigned char)>(0x4631d5)(mode)) return failed(0x53f11c);
    Pixels *surface=nullptr, *back=nullptr;
    bool buffered=*game<int *>(0x53edc8)!=0;
    if (Primary(video,nullptr,&surface,buffered?16:17)) return failed(buffered?0x53f154:0x53f134);
    if (buffered && Back(video,nullptr,&back,16)) return failed(0x53f174);
    return game<P(__cdecl *)(Pixels *,int)>(0x45f130)(surface,at<int>(video,0x1a7e)==15);
} OV_FAILURE(nullptr)
}
