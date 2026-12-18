namespace gameServices {
using views::invoke;
static P &service(int address) { return *game<P *>(address); }
static void destroy(int address, int destructor)
{
    P &object=service(address);
    if (!object) return;
    if (destructor) invoke(destructor,object);
    game<void(__cdecl *)(P)>(0x424b8a)(object);
    object=nullptr;
}
extern "C" void __cdecl CloseGameServices()
try {
    using Action=void(__cdecl *)();
    game<Action>(0x42a610)();
    if (P sound=service(0x53e9d0)) {
        invoke(0x4f28c4,sound);
        invoke(0x4f2a1c,sound);
    }
    game<Action>(0x415239)();
    if (P &hud=service(0x53e848)) {
        views::dispatch(hud,0x9c,1);
        hud=nullptr;
    }
    destroy(0x53e858,0x482b9f);
    destroy(0x53e84c,0x46b13f);
    destroy(0x53e85c,0x4142de);
    destroy(0x53b118,0x425265);
    destroy(0x53f578,0x4672da);
    destroy(0x53afa0,0x421ee8);
    if (P scene=service(0x53e9cc)) invoke(0x4f572e,scene);
    destroy(0x53e9d4,0x501055);
    destroy(0x53e9cc,0x4f40f2);
    destroy(0x53e840,0x4210f3);
    if (P reader=service(0x53e838)) {
        if (P file=invoke<P>(0x49eacb,reader,game<P>(0x53f2dc),1)) invoke(0x49f06d,reader,file);
        invoke(0x4a05a7,reader);
    }
    game<Action>(0x44bc63)();
    destroy(0x53e854,0x469203);
    if (P settings=service(0x53e850)) invoke(0x46a67a,settings);
    destroy(0x53e850,0x469203);
    destroy(0x53e9dc,0);
    game<Action>(0x46285d)();
    if (P manager=service(0x53e83c)) {
        if (P root=at<P>(manager,4)) views::dispatch(root,0xa8,0);
        destroy(0x53e83c,0x4c6b8a);
    }
    destroy(0x53e844,0x4d96e9);
    destroy(0x53e838,0x49ea0e);
    destroy(0x564f14,0x4e68ea);
    destroy(0x53e9d0,0x4f1bee);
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
    P video=service(0x564f14)=invoke<P>(0x4e67a0,views::allocate(0x1ad2));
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
