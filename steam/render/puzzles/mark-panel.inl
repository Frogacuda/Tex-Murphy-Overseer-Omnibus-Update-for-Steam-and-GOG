static void closePuzzleCaption(P self,int base=0x11f5)
{
    P &panel = at<P>(self,base+14);
    if (panel) {
        views::dispatch(panel,0xa8,1);
        puzzle::dispose(panel,0x9c);
        panel = nullptr;
    }
}

static void panelNarration(P self, int base, int bank, int id, int flags)
{
    using views::invoke;
    P &sample = at<P>(self,base);
    if (sample) invoke(gameEntry::closeStream,gameAbi::slot(gameSlot::packReader),sample);
    sample = game<P(__cdecl *)(int,int)>(gameEntry::openSceneResource)(bank,id);
    if (!sample) return;
    P mixer = gameAbi::slot(gameSlot::mixer);
    int channel = at<int>(self,base+4) = AttachNarration(mixer,nullptr,sample);
    if (channel < 0 || channel >= 31) {
        invoke(gameEntry::closeStream,gameAbi::slot(gameSlot::packReader),sample);
        sample = nullptr;
        return;
    }
    at<unsigned>(self,base+10) |= 1u << channel;
    P &panel = at<P>(self,base+14);
    if (flags & 3) {
        invoke(gameEntry::hidePointerView,puzzle::cursor(),1);
        P canvas = gameView::windows().screen;
        P storage = views::allocate(0x128);
        if (storage) {
            panel = invoke<P>(0x49a940,storage,0,raster::state(canvas).height-76,raster::state(canvas).width,76,self);
            gameUI::setRestore(panel);
            captionMode(panel) = CaptionMode::puzzle;
            invoke(0x49b7d7,panel,at<unsigned>(self,base+18)&0xffffff);
            char caption[256]{};
            game<int(__cdecl *)(int,int,char *,int)>(gameEntry::locateSceneResource)(bank,id,caption,0);
            invoke(gameEntry::startVoiceCaption,panel,caption,0);
            views::dispatch(panel,0xa4);
        }
    }
    StartCue(mixer,nullptr,channel);
    // Modal instructions keep the pointer responsive without admitting puzzle input.
    if (flags & 1) {
        DWORD last = GetTickCount();
        for (;;) {
            DWORD now = InstructionClock();
            if (panel && now-last >= 88) {
                views::dispatch(panel,0x84,340);
                last = now;
            }
            int state = invoke<int>(0x4f2850,mixer,channel);
            if (!state || state == 3) break;
        }
        closePuzzleCaption(self,base);
    }
    if (flags & 3) invoke(gameEntry::showGamePointer,puzzle::cursor());
}


extern "C" void __fastcall PlayPuzzleNarration(P self, void *, int bank, int id, int flags)
{
    panelNarration(self,0x11f5,bank,id,flags);
}

extern "C" void __fastcall SpeechInstructions(P self, void *, int bank, int id, int modal)
{
    panelNarration(self,0x241,bank,id,modal ? 1 : 0);
}

extern "C" void __fastcall ShowPanelMarks(P self, void *, int alternate)
{
    auto source = at<raster::Region>(self,0x120f);
    if (source.left > source.right) std::swap(source.left,source.right);
    if (source.top > source.bottom) std::swap(source.top,source.bottom);
    if (alternate) {
        int height = source.bottom-source.top+1;
        source.top += height;
        source.bottom += height;
    }
    controlPaint::Paint paint(nullptr);
    P canvas = paint.canvas;
    raster::state(canvas).key = actionIcons::rgb(canvas,252,0,252);
    controlPaint::enableTransparency(canvas);
    for (int offset : {0x582,0x66a,0x6a4}) {
        int x = at<int>(self,0x14)+at<int>(self,offset+8)-15;
        int y = at<int>(self,0x18)+at<int>(self,offset+12);
        views::invoke(gameEntry::copyCanvasRegion,canvas,x,y,at<P>(self,0x120b),source);
    }
}

extern "C" void __fastcall RunMarkPanel(P self, void *)
{
    using views::invoke;
    invoke(gameEntry::runModalDialog,self);
    if (P child = at<P>(self,0x10c8)) invoke(0x41c25c,child);
    if (*game<P>(0x5677f7) == 3) invoke(0x44bf49,self);
    invoke(0x435e20,self);
    views::dispatch(self,0x100);
    if (!(*game<P>(0x5677f7) & 1)) return;
    auto wait = game<void(__cdecl *)(int,int)>(gameEntry::waitPuzzleInput);
    for (int frame = 1; frame <= 11; ++frame) {
        ShowPanelMarks(self,nullptr,frame&1);
        if (frame == 3) invoke(gameEntry::playPuzzleNarration,self,96,5,2);
        wait(500,0);
    }
    while (at<int>(self,0x11f5)) wait(250,0);
    self[0x11fd] |= 4;
    closePuzzleCaption(self);
    *game<P>(0x5679a1) = 1;
}
