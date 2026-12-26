namespace gameServices {
struct Launch {
    int scene=-1, room=-1, entry=-1, mode=-1;
    bool skipResume=false;
    char drives[27]{};

    void parse(const char *p)
    {
        auto number=[&] {
            int result=0;
            while (*p>='0' && *p<='9') {
                if (result<=214748363) result=result*10+(*p-'0');
                ++p;
            }
            return result;
        };
        while (p && (p=std::strchr(p,'/'))!=nullptr && *++p) {
            switch (std::toupper(static_cast<unsigned char>(*p++))) {
            case 'A': *game<int *>(0x55f4a8)=1; break;
            case 'C': scene=number(); if (scene>0) mode=0; break;
            case 'D': *game<int *>(0x53e9f0)=1; *game<int *>(0x53ea10)=3; break;
            case 'E': entry=number(); break;
            case 'F': *game<int *>(0x53e9f4)=1; break;
            case 'I': skipResume=true; break;
            case 'N': {
                int i=0;
                while (i<26 && std::isalpha(static_cast<unsigned char>(*p)))
                    drives[i++]=char(std::toupper(static_cast<unsigned char>(*p++)));
                drives[i]=0;
                break;
            }
            case 'R': room=number(); mode=1; break;
            }
        }
    }
};

template<class... Args>
static P create(int slot,int size,int constructor,Args... args)
{
    P storage=views::allocate(size);
    if (!storage) throw std::bad_alloc();
    P result=invoke<P>(constructor,storage,args...);
    if (!result) {
        game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(storage);
        throw std::bad_alloc();
    }
    return service(slot)=result;
}

static P loadSettings(const Launch &launch)
{
    char *directory=game<char *>(0x53e878);
    DWORD length=GetCurrentDirectoryA(256,directory);
    if (!length || length>=256) strcpy_s(directory,256,".");
    P defaults=create(gameSlot::defaults,0x22c,0x469130,"Default.ini");
    invoke(0x40c2a0,defaults,1);
    P settings=create(gameSlot::settings,0x22c,0x469130,"Tex.ini");
    OFSTRUCT info{};
    if (SettingsExist("Tex.ini",&info,OF_EXIST)!=HFILE_ERROR) {
        std::memcpy(settings+0x1a5,launch.drives,sizeof launch.drives);
        invoke(0x40c2a0,settings,0);
    } else {
        CopyGameOptions(settings,nullptr,defaults);
        if (*launch.drives) std::memcpy(settings+0x1a5,launch.drives,sizeof launch.drives);
        strcpy_s(reinterpret_cast<char *>(settings),13,"Tex.ini");
        sceneFiles::ValidateDriveChoices(settings,nullptr);
    }
    LocalVolumes();
    int &debug=*game<int *>(0x53ea10);
    if (!debug) {
        debug=at<int>(settings,0x10d);
        if (debug>=1) *game<int *>(0x53e9f0)=1;
    }
    *game<int *>(0x53ea14)=at<int>(settings,0x111);
    *game<int *>(0x53ea0c)=at<int>(settings,0x199);
    return settings;
}

static void loadPlayer(P settings)
{
    P player=game<P>(gameSlot::profile);
    invoke(0x446d23,player);
    CreateDirectoryA("games",nullptr);
    CreateDirectoryA("players",nullptr);
    char file[40];
    std::snprintf(file,sizeof file,"%.32s.plr",reinterpret_cast<char *>(settings+0xd9));
    if (invoke<int>(0x491972,player,file,player,1)==-1) {
        invoke(0x44654e,player,0,0);
        settings[0xd9]=0;
    }
}

static void selectStart(Launch &launch,P root,P resources,P player,P hud)
{
    if (launch.mode<0) game<void(__cdecl *)(P)>(0x407da2)(root);
    invoke(gameEntry::showChapterArtwork,hud,0);
    if (!launch.skipResume && invoke<int>(0x491138,player)) {
        char title[50]{},message[150]{};
        gameUI::getString(resources,46,title,50);
        gameUI::getString(resources,47,message,150);
        if (invoke<int>(gameEntry::windowMessageDialog,root,message,title,4)==IDYES && !invoke<int>(0x49154c,player)) {
            launch.scene=*game<unsigned short *>(0x567733);
            launch.room=*game<unsigned short *>(0x567730);
            launch.mode=*game<P>(0x567735)?0:1;
            launch.entry=launch.mode?0:*game<unsigned short *>(0x567739);
        }
    }
    views::dispatch(hud,0xac);
}

extern "C" int StartGame(HINSTANCE module,const char *arguments,int show)
try {
    *game<P *>(0x53b014)=static_cast<P>(_AddressOfReturnAddress());
    if (FindWindowA("Tex Murphy: Overseer","Tex Murphy: Overseer")) {
        char message[256]{};
        LoadStringA(module,16002,message,sizeof message);
        MessageBoxA(nullptr,message,"Tex Murphy: Overseer",MB_ICONWARNING);
        return 0;
    }
    Launch launch;
    launch.parse(arguments);
    P reader=create(gameSlot::packReader,0x3a,0x49e8e3,16);
    P settings=loadSettings(launch);
    P canvas=service(0x564f00)=OpenGameDisplay(module,show,static_cast<unsigned char>(at<int>(settings,0xf9)));
    if (!canvas) return 1;
    service(0x564f18)=invoke<P>(gameEntry::openGameArchive,reader,"GRAPHIC8.LS",0);
    if (!service(0x564f18)) {
        diagnostics::log("Cannot open GRAPHIC8.LS");
        CloseGameServices();
        return 1;
    }
    using Action=void(__cdecl *)();
    P resources=create(gameSlot::resources,0xd0,0x4d9629,module);
    P manager=create(gameSlot::windows,0xdc,0x4c6170,canvas,service(gameSlot::video));
    game<Action>(0x46238b)();
    P root=gameView::windows(manager).root;
    create(gameSlot::helpHistory,0x3fb,0x421062,"TexHelp.CMD");
    int width=at<raster::Region>(root,0x14).width();
    *game<int *>(0x53e834)=width==800?0:width==1024?1:width==1152?2:width==1280?3:4;
    game<Action>(0x484c94)();
    P view=create(gameSlot::scene,0xba0,0x4f3ea0);
    loadPlayer(settings);
    int x,y,w,h;
    ViewSize(settings,nullptr,&x,&y,&w,&h);
    invoke(0x4f6de2,view,x,y,h,w);
    int soundMode=*game<int *>(0x53e9fc)=at<int>(settings,0x191);
    P mixer=create(gameSlot::mixer,0x104,0x4f15c0,soundMode);
    invoke(0x4f2cee,mixer,10,at<int>(settings,0x29)/100.f);
    SoundLevel(mixer,nullptr,gameView::preferences(settings).effectsMuted?0.f:gameView::preferences(settings).masterLevel/100.f);
    P renderer=create(gameSlot::renderer,0x3084,0x500dc0,service(gameSlot::video),2);
    views::dispatch(renderer,0);
    invoke(0x4f4179,view,renderer,*game<int *>(0x53ea04));
    invoke(gameEntry::setCursor,manager,5);
    *game<int *>(0x53ea00)=at<int>(settings,0x109);
    create(gameSlot::movies,0x1c,0x496950);
    create(0x53afa0,0x54d,0x421e40);
    create(0x53f578,0x320,0x466ff0);
    create(0x53b118,0x10b,0x424bb0);
    create(gameSlot::script,0x992,0x414260);
    create(gameSlot::chapter,0x130,0x46b070);
    create(0x53e858,12,0x482b60);
    P hud=create(gameSlot::rootView,0xc8,0x41cd40);
    P player=game<P>(gameSlot::profile);
    selectStart(launch,root,resources,player,hud);
    int setup[11]={1,4,1,1,0,0,2,3,0,0,0};
    views::dispatch(renderer,0x14,setup);
    int aa=*game<int *>(0x53e9e0)=at<int>(settings,0x185);
    int filter=*game<int *>(0x53e9e4)=at<int>(settings,0x189);
    int anisotropy=*game<int *>(0x53e9e8)=at<int>(settings,0x18d);
    views::dispatch(renderer,0x20,filter,aa,anisotropy);
    if (!gameView::preferences(settings).musicMuted) InitializeScore();
    MusicLevel(0);
    if (launch.mode==0 || launch.mode==1) {
        invoke(0x41e57f,hud);
        int entry=launch.entry<0?launch.mode:launch.entry;
        if (launch.mode) invoke(0x483563,service(0x53e858),launch.room,entry,0);
        else invoke(gameEntry::loadGameChapter,service(gameSlot::chapter),launch.scene,entry,0);
    } else invoke(0x41e46a,hud);
    game<Action>(0x46295c)();
    if (!*game<int *>(0x53e9f8)) invoke(0x490f8a,player);
    ShutdownScore();
    if (at<int>(mixer,0xf4)) invoke(0x4f2984,mixer);
    *game<int *>(0x564efc)=0;
    CloseGameServices();
    game<Action>(0x4249a7)();
    return 0;
} OV_FAILURE(1)
}
