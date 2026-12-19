namespace roomLoading {
using views::invoke;
using views::dispatch;

static void dismiss(P &gauge)
{
    if (!gauge) return;
    P old = gauge;
    gauge = nullptr;
    invoke(0x485957,old);
    puzzle::dispose(old,0x9c);
}

static int load(P view,const char *path,int room,int slot,bool restore)
{
    if (!path || !*path || strnlen_s(path,256)>=256) return E_INVALIDARG;
    P &scene = at<P>(view,0x11c);
    if (restore && !scene) return -1;
    invoke(gameEntry::closeMovie,gameAbi::slot(gameSlot::movies),0);
    P video = gameAbi::slot(gameSlot::video);
    P raster = at<P>(view,0x114);
    if ((at<int>(video,0x1ac6)&8) && !invoke<int>(0x4e6c09,video,17))
        invoke(0x4f942d,view);
    invoke(0x4e7988,video);
    dispatch(raster,0x3c);
    int &loading = at<int>(view,0x10c);
    int &animate = at<int>(view,0x924);
    loading = animate = 1;
    if (!restore) {
        invoke(gameEntry::showChapterArtwork,gameAbi::slot(gameSlot::rootView),0);
        at<int>(view,0x998) = slot;
        memmove(view+8,path,strlen(path)+1);
        path = reinterpret_cast<char *>(view+8);
        at<int>(view,0x108) = room;
        invoke(0x4f8114,view);
    }
    invoke(gameEntry::selectPointerStyle,puzzle::cursor(),6);
    P &gauge = *game<P *>(0x5952fc);
    // A display change can interrupt the progress dialog's message pump.
    // Restart an incomplete load, but keep the live scene on ordinary restores.
    if (restore && gauge) {
        dismiss(gauge);
        invoke(gameEntry::closeSceneView,view);
        return load(view,path,room,slot,false);
    }
    if (restore && *game<P>(0x567735)) {
        invoke(gameEntry::closeSceneView,view);
        loading = 0;
        return 0;
    }
    P strings = gameAbi::slot(gameSlot::resources);
    char fmt[128]{},name[128]{},caption[256]{};
    invoke(gameEntry::getString,strings,restore?16018:16017,fmt,128);
    invoke(gameEntry::getString,strings,5000+room,name,128);
    snprintf(caption,sizeof caption,fmt,name);
    auto fail = [&]() {
        dismiss(gauge);
        invoke(gameEntry::selectPointerStyle,puzzle::cursor(),5);
        loading = 0;
        invoke(gameEntry::closeSceneView,view);
        return -1;
    };
    P dialog = views::allocate(0x222);
    if (!dialog) return fail();
    P owner = gauge = invoke<P>(0x4850c4,dialog,at<P>(puzzle::manager(),4),100.f,caption,view+8);
    if (!owner) return fail();
    invoke(0x485392,gauge);
    if (owner!=gauge) return 0;
    if (restore) {
        at<HFILE>(scene,0) = HFILE_ERROR;
        sceneFiles::ReopenSceneTextures(scene,nullptr,path,0,0,0);
    } else {
        at<P>(view,0x120) = nullptr;
        P storage = views::allocate(0x24c);
        if (!storage) return fail();
        scene = sceneFiles::InitializeRoomResources(storage,nullptr,path,0,0,0);
    }
    if (owner!=gauge) return 0;
    if (!scene || at<HFILE>(scene,0)==HFILE_ERROR || !at<P>(scene,0xa4) ||
        !at<P>(scene,0xcc) || !at<P>(scene,0x128) || !at<P>(scene,0x12c) ||
        !at<P>(at<P>(scene,0x128),8) || !at<P>(at<P>(scene,0x12c),8) ||
        at<unsigned>(scene,0x60)>256 || at<unsigned>(scene,0x68)>64) return fail();
    if (!restore) {
        invoke(0x509cbf,scene,slot+(at<int>(raster,12)?2:0));
        P camera = at<P>(view,0x118);
        at<float>(camera,0x3b0) = at<float>(scene,0xc8);
        invoke(0x50e5a7,camera);
        for (int i=0;i<at<int>(scene,0x68);++i) {
            at<int>(view,0x9a4+8*i) = 0;
            at<int>(view,0x9a0+8*i) = invoke<int>(0x5118dc,at<P>(scene,0xa0)+464*i);
        }
        at<P>(view,0x120) = views::allocate(4+4*at<unsigned>(scene,0x40));
        if (!at<P>(view,0x120)) return fail();
    }
    P current = scene;
    int count = at<int>(scene,0x60);
    bool success = true;
    for (int i=0;i<count;++i) {
        unsigned &handle = at<unsigned>(view,0x128+8*i);
        if (restore) at<unsigned>(view,0x124+8*i) = handle;
        if (dispatch<int>(raster,0x34,scene,i,&handle)) { success=false; break; }
        if (i%10==9) game<void(__cdecl *)(float)>(0x4f49d3)(1000.f/count);
        if (owner!=gauge || scene!=current) return 0;
    }
    if (!restore) game<void(__cdecl *)()>(0x42aa45)();
    if (owner!=gauge || scene!=current) return 0;
    if (at<int>(scene,0x34)) animate = 0;
    invoke(0x508e57,scene,success && animate ? 1 : 0);
    if (!success) return fail();
    dismiss(gauge);
    dispatch(raster,0x14,0);
    invoke(gameEntry::selectPointerStyle,puzzle::cursor(),5);
    for (int drain : {0x42a82a,0x42a89e})
        game<void(__cdecl *)(P)>(drain)(*game<P *>(0x53e830));
    loading = 0;
    at<int>(view,0x110) = 1;
    return 0;
}
}

extern "C" int __fastcall EnterRoomView(P view,void *,const char *path,int room,int slot)
{
    return roomLoading::load(view,path,room,slot,false);
}

extern "C" int __fastcall RestoreRoomView(P view,void *)
{
    return roomLoading::load(view,reinterpret_cast<char *>(view+8),
                             at<int>(view,0x108),at<int>(view,0x998),true);
}
