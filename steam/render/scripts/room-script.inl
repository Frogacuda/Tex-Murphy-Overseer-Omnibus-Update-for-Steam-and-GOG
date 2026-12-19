namespace chapterSetup {
static P roomCaption() { return at<P>(gameAbi::slot(gameSlot::rootView),0xc4); }
static void visitClips(short *data) {
    P caption=roomCaption();
    bool large=at<int>(itemResources::screen(),12)==600;
    CaptionMove(caption,nullptr,large?75:15,large?500:420,580,large?100:80);
    caption[0x127]=1;
    while (*data!=-1) {
        int bank=*data++, id=*data++, voice=*data++;
        char path[256]{};
        P resource=nullptr;
        for (int attempt=0;attempt<4 && !resource;++attempt) {
            game<int(__cdecl *)(int,int,char *,int)>(gameEntry::locateSceneResource)(bank,id,path,0);
            resource=game<P(__cdecl *)(int,int)>(gameEntry::openSceneResource)(bank,id);
        }
        if (!resource) {
            P message=invoke<P>(gameEntry::lookupGameString,gameAbi::slot(gameSlot::resources),16004);
            invoke(gameEntry::windowMessageDialog,at<P>(puzzle::manager(),4),message,path,2);
            continue;
        }
        P settings=gameAbi::slot(gameSlot::settings);
        if (!voice) {
            invoke(gameEntry::closeStream,gameAbi::slot(gameSlot::packReader),resource);
            auto &start=*game<P>(0x5678d1);
            PlayFilmSequence(gameAbi::slot(gameSlot::movies),nullptr,path,at<int>(settings,0x169),start,0);
            start=0;
        } else {
            invoke(gameEntry::startVoiceCaption,caption,path,int(!*game<P>(0x567735)));
            P mixer=gameAbi::slot(gameSlot::mixer);
            int cue=AttachNarration(mixer,nullptr,resource);
            int volume=at<int>(settings,0x105)||at<int>(settings,0x21)?0:at<int>(settings,0x2d);
            invoke(0x4f2cee,mixer,cue,float(volume/100.0));
            StartCue(mixer,nullptr,cue);
            invoke(0x49ad71,caption,cue);
            at<int>(gameAbi::slot(gameSlot::script),0x98d)=cue;
            scriptPlayback::waitForVoice(mixer,cue);
            invoke(gameEntry::clearVoiceCaption,caption);
            invoke(gameEntry::closeStream,gameAbi::slot(gameSlot::packReader),resource);
        }
    }
}

extern "C" int __fastcall SelectRoomScript(P self,void *,int room,int entry,short *data) {
    auto record=[&] {
        *game<short *>(0x567730)=short(room);
        *game<P>(0x567732)=BYTE(entry);
    };
    record();
    for (int list=0;list<2;++list) while (*data++!=-1) {}
    int scriptId=*data++;
    char name[]="r00.dat";
    filename(name,scriptId);
    P script=gameAbi::slot(gameSlot::script);
    if (!invoke<int>(0x41461f,script,game<P>(room?0x540350:0x540360),room?name:game<char *>(0x540368))) return 0;
    int geometry=*data++;
    data=invoke<short *>(0x4144e1,script,data);
    for (int offset : {0x66a,0x34a}) {
        for (int i=0;;++i) {
            if (i>=200) return 0;
            short bank=at<short>(script,offset+2*i)=*data++;
            if (bank==-1) break;
            at<short>(script,offset+400+2*i)=*data++;
        }
    }
    for (int method : {0x41454b,0x4145b5,0x41447f}) data=invoke<short *>(method,script,data);
    int slot=*data++;
    if (!game<P>(0x5691e3)[room]) {
        game<P>(0x5691e3)[room]=1;
        visitClips(data);
    }
    if (room) {
        P view=gameAbi::slot(gameSlot::scene);
        if (at<int>(self,4)==room && at<P>(view,0x11c)) invoke(0x4f7f4f,view);
        else {
            char path[256]{};
            if (!game<int(__cdecl *)(int,int,char *,int)>(gameEntry::locateSceneResource)(geometry,0,path,1)) return 0;
            invoke(gameEntry::closeSceneView,view);
            if (EnterRoomView(view,nullptr,path,room,slot)) {
                invoke(gameEntry::storeResumeSlot,game<P>(gameSlot::profile));
                P strings=gameAbi::slot(gameSlot::resources);
                P message=invoke<P>(gameEntry::lookupGameString,strings,16015);
                P title=invoke<P>(gameEntry::lookupGameString,strings,16016);
                invoke(gameEntry::windowMessageDialog,at<P>(puzzle::manager(),4),title,message,2);
                game<void(__cdecl *)()>(0x461ca7)();
                ExitProcess(UINT(-1));
            }
        }
    }
    at<int>(self,4)=room;
    record();
    return 1;
}

extern "C" int __fastcall EnterRoomScript(P self,void *,int room,int entry,int) {
    invoke(gameEntry::closeMovie,gameAbi::slot(gameSlot::movies),0);
    for (int i=0;i<4;++i) game<short *>(0x55f178)[2*i]=-1;
    *game<P>(0x567958)=0;
    char name[]="r00.dat";
    filename(name,room);
    if (!invoke<int>(0x482c5e,self,game<P>(0x54037c),name)) return 0;
    P map=at<P>(self,0);
    if (!map) return 0;
    auto data=reinterpret_cast<short *>(map+at<int>(map,4));
    invoke(0x4f2984,gameAbi::slot(gameSlot::mixer));
    if (at<int>(self,4)!=room && room>0) invoke(gameEntry::closeSceneView,gameAbi::slot(gameSlot::scene));
    int loaded=SelectRoomScript(self,nullptr,room,entry,data);
    P caption=roomCaption();
    CaptionMove(caption,nullptr,at<int>(itemResources::screen(),12)==600?140:60,5,520,105);
    caption[0x127]=0;
    if (!loaded) return 0;
    if (room>0) invoke(0x483869,self,entry);
    P script=gameAbi::slot(gameSlot::script);
    invoke(0x4147f1,script,0,1);
    *script=1;
    at<int>(self,8)=1;
    *game<P>(0x567735)=script[0x25]=0;
    *game<P>(0x569630)=*game<P>(0x569631)=1;
    *game<P>(0x5679ce)=entry==0;
    *game<P>(0x5679ff)=0;
    invoke(0x41e57f,gameAbi::slot(gameSlot::rootView));
    invoke(0x414943,script,0);
    if (entry) invoke(0x41491e,script,100);
    return 1;
}
}
