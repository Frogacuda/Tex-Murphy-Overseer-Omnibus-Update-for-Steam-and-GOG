namespace scriptPlayback {
using views::invoke;
static void prepare(int voice) {
    P scene = gameAbi::slot(gameSlot::rootView);
    invoke(0x41e969, scene, voice);
    invoke(0x47f93c, at<P>(scene, 0xbc));
}

static int nextIndex(P script) {
    return *at<P>(script, 0x14)++;
}

static void waitForVoice(P mixer,int cue) {
    game<void(__cdecl *)()>(0x42aa45)();
    for (;;) {
        int state = invoke<int>(0x4f2850,mixer,cue);
        if (game<int(__cdecl *)(int)>(0x42ab6f)(5) == -1) {
            StopCue(mixer,nullptr,cue);
            break;
        }
        if (!state || state == 3) break;
    }
}
static void speak(P script, bool modal) {
    if (modal) {
        prepare(1);
        invoke(gameEntry::selectPointerStyle, puzzle::cursor(), 6);
    }
    P mixer = gameAbi::slot(gameSlot::mixer);
    auto &channel = at<int>(script, 0x98d);
    StopCue(mixer, nullptr, channel);
    const int index = nextIndex(script);
    *game<short *>(0x55f178) = short(index);
    int bank = at<short>(script, 0x66a + index*2);
    int id = at<short>(script, 0x7fa + index*2);
    P overlay = at<P>(gameAbi::slot(gameSlot::rootView), 0xc4);
    P sample = nullptr;
    for (int attempt=0; attempt<4 && !sample; ++attempt) {
        char name[256]{};
        if (game<int(__cdecl *)(int,int,char *,int)>(gameEntry::locateSceneResource)(bank,id,name,0))
            invoke(gameEntry::startVoiceCaption,overlay,name,int(modal && !*game<P>(0x567735)));
        sample = game<P(__cdecl *)(int,int)>(gameEntry::openSceneResource)(bank,id);
    }
    if (sample) {
        const int cue = AttachNarration(mixer,nullptr,sample);
        P options = gameAbi::slot(gameSlot::settings);
        int volume = at<int>(options,0x105) || at<int>(options,0x21) ? 0 : at<int>(options,0x2d);
        invoke(0x4f2cee,mixer,cue,float(invoke<int>(0x414380,script)*volume/10000.0));
        StartCue(mixer,nullptr,cue);
        invoke(0x49ad71,overlay,cue);
        channel = cue;
        if (modal) {
            waitForVoice(mixer,cue);
            invoke(gameEntry::setCursor,puzzle::manager(),5);
        }
    }
    if (modal) invoke(gameEntry::clearVoiceCaption,overlay);
}
extern "C" void __fastcall BeginScriptVoice(P self, void *) { speak(self,false); }
extern "C" void __fastcall ModalScriptVoice(P self, void *) { speak(self,true); }

extern "C" void __fastcall ScriptMovie(P self, void *) {
    invoke(0x414451,self);
    invoke(0x414451,self);
    int index = nextIndex(self);
    int bank = at<short>(self,0x34a+index*2), id = at<short>(self,0x4da+index*2);
    char path[256]{};
    P file = nullptr;
    for (int attempt=0; attempt<4 && !file; ++attempt) {
        game<int(__cdecl *)(int,int,char *,int)>(gameEntry::locateSceneResource)(bank,id,path,0);
        file = game<P(__cdecl *)(int,int)>(gameEntry::openSceneResource)(bank,id);
    }
    if (file) invoke(gameEntry::closeStream,gameAbi::slot(gameSlot::packReader),file);
    if (!file || !path[0]) {
        P msg = invoke<P>(gameEntry::lookupGameString,gameAbi::slot(gameSlot::resources),16004);
        invoke(gameEntry::windowMessageDialog,at<P>(puzzle::manager(),4),msg,path,2);
        return;
    }
    prepare(0);
    auto &start = *game<P>(0x5678d1);
    self[0x23] = BYTE(PlayFilmSequence(gameAbi::slot(gameSlot::movies),nullptr,path,
        at<int>(gameAbi::slot(gameSlot::settings),0x169),start,0));
    start = 0;
    if (self[0x21] && !self[0x23]) invoke(0x42efa0,at<P>(gameAbi::slot(gameSlot::rootView),0xb0));
}
}
