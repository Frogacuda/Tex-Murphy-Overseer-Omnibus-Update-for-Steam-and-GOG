namespace roomFrame {
using views::invoke;
using views::dispatch;
using walking::Vec;
static void advanceClock() {
    auto &frames=*game<DWORD *>(0x55f154);
    if (++frames<=10) return;
    DWORD now=*game<DWORD *>(0x55f15c)=timeGetTime();
    auto &last=*game<DWORD *>(0x55f164);
    *game<DWORD *>(0x55f168)=(std::min)(now-last,500ul);
    last=now;
    auto &sample=*game<DWORD *>(0x55f160), &previous=*game<DWORD *>(0x55f158);
    if (now-sample>125) {
        *game<float *>(0x55f16c)=float((frames-previous)*1000.0/(now-sample));
        sample=now;
        previous=frames;
    }
}
static void diagnostics(P view,P camera,P scene,Vec position) {
    int mode=*game<int *>(0x53ea10);
    if (mode<1) return;
    P canvas=*game<P *>(0x564f00);
    auto line=[&](int y,int format,auto... args) {
        char text[192]{};
        _snprintf_s(text,sizeof text,_TRUNCATE,game<const char *>(format),args...);
        at<int>(canvas,0x90)=*game<int *>(0x594008);
        raster::state(canvas).penX=3;
        raster::state(canvas).penY=y;
        invoke(0x4b5989,*game<P *>(0x53e860),canvas,text,0);
    };
    bool debug=*game<int *>(0x53e9f0)!=0;
    if (*game<int *>(0x53e9f4)) {
        double fps=*game<float *>(0x55f16c);
        if (debug) {
            line(3,0x55f344,fps,at<int>(camera,0x3c4),at<int>(scene,0xe0));
            if (mode>=2 && mode!=5) {
                int total=*game<int *>(0x55f18c);
                line(19,0x55f36c,total,total-*game<int *>(0x55f190));
            }
        } else line(raster::state(itemResources::screen()).height-20,0x55f390,
                    invoke<P>(gameEntry::lookupGameString,gameAbi::slot(gameSlot::resources),16000),fps);
    }
    if (debug && mode>=3 && mode!=5) {
        line(35,0x55f39c,*game<int *>(0x55f194),*game<int *>(0x55f198));
        line(51,0x55f3b0,int(short(position.x*16)),int(short(position.y*16)),int(short(position.z*16)));
        line(67,0x55f3c8,int(short(at<float>(view,0x934))),invoke<int>(0x509d19,scene));
    }
    if (mode==5) line(83,0x55f3e4,int(*game<short *>(0x55f178)));
}
static void bind(P surface,P pixels) {
    P screen=itemResources::screen();
    game<void(__cdecl *)(P,P)>(0x4ad6fd)(surface,at<P>(screen,0x7c));
    game<void(__cdecl *)(P,P)>(0x4ad590)(pixels,at<P>(screen,0x44));
}
using Callback=int(__cdecl *)(int);
extern "C" int __fastcall DrawRoomFrame(P view,void *,Callback callback,int arg) {
    auto &active=*game<int *>(0x564efc), &abortFrame=*game<int *>(0x53ea1c);
    if (!active || !at<P>(view,0x11c)) return 0;
    invoke(gameEntry::closeMovie,gameAbi::slot(gameSlot::movies),0);
    if (at<int>(view,0x950)) invoke(0x4f80a3,view);
    invoke(0x41d612,gameAbi::slot(gameSlot::rootView),0);
    abortFrame=0;
    P video=gameAbi::slot(gameSlot::video);
    if (at<int>(video,0x1ac6)&8) {
        int busy=invoke<int>(0x4e6c09,video,17);
        if (!busy) invoke(0x4f942d,view);
        if (*game<int *>(0x53ea10)==4)
            invoke(gameEntry::windowMessageDialog,gameView::windows().root,game<P>(busy?0x55f320:0x55f2f4),
                   game<P>(busy?0x55f30c:0x55f2e0),2);
    }
    if (view[8] && !at<int>(view,0x110)) {
        int error=invoke<int>(0x4f585a,view);
        if (error) return error;
    }
    P camera=at<P>(view,0x118),scene=at<P>(view,0x11c),renderer=at<P>(view,0x114);
    dispatch(renderer,0x24);
    invoke(0x50e5a7,camera);
    if (controls::pause.resume)
        controls::pause.restart(timeGetTime(),*game<DWORD *>(0x55f164),*game<DWORD *>(0x55f168));
    DWORD elapsed=*game<DWORD *>(0x55f168);
    // Record only the first vertical change after loading, never typed keys.
    auto &until=controls::pause.traceUntil;
    const float oldY=at<float>(view,0x92c), oldPitch=at<float>(view,0x938);
    WheelTick(view,nullptr,elapsed);
    if (until && LONG(until-timeGetTime())<=0) until=0;
    if (until && (oldY!=at<float>(view,0x92c) || oldPitch!=at<float>(view,0x938))) {
        diagnostics::log("Post-load camera: %lu ms, eye %.3f -> %.3f, pitch %.2f -> %.2f, lift %.3f, center %d, crouch %d, single %d",
            elapsed,oldY,at<float>(view,0x92c),oldPitch,at<float>(view,0x938),at<float>(view,0x964),
            at<int>(view,0x94c),int(controls::motion.moving),at<int>(view,0x994));
        until=0;
    }
    if (at<int>(view,0x994)) {
        invoke(0x4f8114,view);
        at<int>(view,0x994)=0;
    }
    Vec eye{};
    invoke(0x50d54d,camera,&eye.x,&eye.y,&eye.z);
    invoke(0x50ae9d,scene,&eye);
    invoke(0x4f9707,view,elapsed);
    invoke(0x50ce87,scene);
    bool alternate=at<int>(view,0x990)==3;
    if (!alternate) walking::position(camera,eye);
    if (invoke<int>(0x50d0f5,scene,eye,camera+0x2e0)>0)
        invoke(alternate?0x50fef7:0x50f88c,camera,at<P>(scene,0xcc),at<int>(scene,0xe0),at<P>(scene,0x114));
    if (!active || abortFrame) return 0;
    Vec position{},up{},forward{};
    walking::position(camera,position);
    invoke(0x50d9b8,camera,&up);
    invoke(0x50d9f3,camera,&forward);
    P mixer=gameAbi::slot(gameSlot::mixer);
    invoke(0x4f2a74,mixer,&position,&forward,&up);
    invoke(0x4f1e1d,mixer,scene);
    int result=dispatch<int>(renderer,0x2c,at<P>(camera,0x3b4),at<P>(camera,0x3bc),
        at<P>(camera,0x3c0),at<int>(camera,0x3c8),at<int>(camera,0x3c4));
    if (!active || abortFrame) return 0;
    advanceClock();
    Pixels *back=nullptr;
    if (FAILED(Back(video,nullptr,&back,0))) return E_FAIL;
    bind(reinterpret_cast<P>(back),at<P>(video,0x1aa2));
    HidePointerView(puzzle::cursor(),nullptr,0);
    dispatch(gameView::windows().root,0x74,1);
    if (callback && callback(arg)) dispatch(gameView::windows().root,0x74,1);
    diagnostics(view,camera,scene,position);
    dispatch(renderer,0x30);
    P front=nullptr;
    invoke(0x4e83ad,video,&front);
    bind(front,at<P>(video,0x1a9e));
    AfterWorld();
    return result;
}
}
