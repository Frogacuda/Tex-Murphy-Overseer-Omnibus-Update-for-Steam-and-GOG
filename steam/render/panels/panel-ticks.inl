namespace panelTicks {
using views::invoke;
using views::dispatch;
static bool finished(int cue) {
    int state = invoke<int>(0x4f2850,gameAbi::slot(gameSlot::mixer),cue);
    return state == 0 || state == 3;
}

extern "C" void __fastcall SpeechPanelTick(P self, void *, int timer) {
    if (timer == 231) gameUI::stopTimer(puzzle::manager(), self, timer);
    if (timer == 101 && at<P>(self,0x241) && finished(at<int>(self,0x245))) {
        at<P>(self,0x241) = nullptr;
        self[0x249] |= self[0x24a];
        self[0x24a] = 0;
    }
    if (timer != 100) return;
    P track = self+0x139+8*at<int>(self,0x191);
    int count = at<int>(track,4);
    int &frame = at<int>(self,0x18d);
    if (++frame >= count) frame = 0;
    P target = gameUI::dialogItem(self,2045), sheet = at<P>(track,0);
    if (!target || !sheet || count <= 0) return;
    int w = at<int>(sheet,8), h = at<int>(sheet,12)/count;
    controlPaint::Paint paint(nullptr);
    invoke(gameEntry::copyCanvasRegion,paint.canvas,at<int>(target,0x14),at<int>(target,0x18),sheet,
           w<0?w:0,frame?h:(h<0?h:0),w>0?w:0,frame?4*h-1:(h>0?h:0));
}

extern "C" void __fastcall PollInspection(P self, void *, int timer) {
    int &busy = at<int>(self,0x293);
    if (timer != 10 || busy) return;
    busy = 1;
    int &active = at<int>(self,0x105), &cue = at<int>(self,0x252);
    auto close = [&] { active = 0; dispatch(self,0x10); };
    if (active) {
        if (at<int>(self,0x266)>=0 && !at<int>(self,0x24e) && finished(cue)) {
            at<int>(self,0x24e) = 1;
            cue = -1;
            int item = *game<int *>(0x564a50);
            if (item == 132 || item == 156) close();
        }
        if (P animation = at<P>(self,0x189)) {
            controlPaint::Paint paint(nullptr);
            if (invoke<int>(0x4735e5,animation,0)) {
                P frame = at<P>(self,0x18d);
                // TickCaptionButton updates the independent speech plane on cue changes.
                invoke(gameEntry::blitCanvas,paint.canvas,at<int>(self,0x272),at<int>(self,0x276),frame);
            }
        } else if (cue == -1) active = 0;
    }
    if ((GetAsyncKeyState(VK_ESCAPE)|GetAsyncKeyState(VK_RETURN)|GetAsyncKeyState(VK_SPACE)|
         GetAsyncKeyState(VK_RBUTTON)|GetAsyncKeyState(VK_LBUTTON)) & 0x8000) close();
    busy = 0;
}

extern "C" void __fastcall DragNavigationAxis(P self, void *, int x, int y) {
    int mode = at<int>(self,0x90);
    if (mode != 5 && mode != 6) return invoke(0x406452,self,x,y);
    if (!at<int>(self,0x120)) return;
    if (!(GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON)&0x8000))
        return dispatch(self,0x3c,x,y);
    float speed = controls::pointerSpeed();
    auto rate = [&](int value,int offset) {
        int extent = at<int>(self,offset+8);
        float delta = extent ? float(at<int>(self,offset)-value)/extent : 0.f;
        return std::clamp(delta,-1.f,1.f)*speed;
    };
    P scene = gameAbi::slot(gameSlot::scene);
    invoke(0x4f8592,scene,rate(x,0x134));
    invoke(0x4f84e3,scene,rate(y,0x138));
    at<int>(self,0x144)=x;
    at<int>(self,0x148)=y;
}

extern "C" void __fastcall AnimateCodePage(P self, void *) {
    auto &movie = at<P>(self,0xce5);
    auto &delay = at<int>(self,0xce9);
    auto &closed = at<int>(self,0x84);
    bool missing = false;
    {
        controlPaint::Paint paint(nullptr);
        invoke(gameEntry::clearPageArea,self,paint.canvas);
        P storage = views::allocate(0xb3);
        movie = storage ? invoke<P>(0x472930,storage) : nullptr;
        P file = game<P(__cdecl *)(int,int)>(gameEntry::openSceneResource)(66,99);
        missing = !file || !movie;
        if (file) invoke(gameEntry::closeStream,gameAbi::slot(gameSlot::packReader),file);
        if (!missing) {
            char name[256]{};
            game<int(__cdecl *)(int,int,char *,int)>(gameEntry::locateSceneResource)(66,99,name,0);
            auto &area = *game<raster::Region *>(0x564b38);
            int x = at<int>(self,0x14)+area.left+(abs(area.right-area.left)-389)/2;
            if (invoke<int>(gameEntry::loadPuzzleAnimation,movie,name,0,paint.canvas,x,at<int>(self,0x18)+area.top,256,0)) {
                invoke(gameEntry::saveAnimationBackground,movie,1);
                gameUI::startTimer(puzzle::manager(), self, 1, {52});
                self[0xced]=0;
                while (!closed && !self[0xced]) DialogDispatch(puzzle::manager());
                gameUI::stopTimer(puzzle::manager(), self, 1);
            }
            if (!closed) game<void(__cdecl *)(int,int)>(gameEntry::waitPuzzleInput)(2000,0);
        }
    }
    if (movie) {
        invoke(0x47298f,movie);
        game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(movie);
        movie = nullptr;
    }
    if (missing) delay = 100000;
    if (missing || !closed) invoke(gameEntry::paintAnswerPage,self,1);
    if (!missing && !closed) delay = 10;
}
}
