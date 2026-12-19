namespace viewMotion
{
extern "C" void __fastcall SetSceneScale(P view, void *, short value)
{
    at<float>(view, 0x940) = value / 65535.f;
}

extern "C" void __fastcall SetStandingHeight(P view, void *, short height)
{
    at<float>(view, 0x944) = height / 16.f;
}

extern "C" int __fastcall CheckViewDisplay(P view, void *)
{
    int status = views::invoke<int>(0x4e7988, gameAbi::slot(gameSlot::video));
    if (status) return status;
    if (views::dispatch<int>(at<P>(view, 0x114), 0x3c))
        views::invoke(0x4f585a, view);
    at<int>(view, 0x950) = 0;
    return 0;
}

struct Rates {
    float forward, sideways, pitch, turn, vertical;
};
static_assert(sizeof(Rates) == 20);

static Rates &rates(P view) { return at<Rates>(view, 0x954); }
static Rates &preset(P view) { return at<Rates>(view, 0x968); }

extern "C" void __fastcall SetWalkPreset(P view, void *, int index)
{
    preset(view) = game<Rates *>(0x55f1a0)[index];
}

extern "C" void __fastcall StopViewMotion(P view, void *)
{
    rates(view) = {};
}

static void center(int &direction, float delta)
{
    if (delta > 0) direction = 1;
    else if (delta < 0) direction = -1;
}

extern "C" void __fastcall CenterPitch(P view, void *)
{
    center(at<int>(view, 0x948), -12.f - at<float>(view, 0x938));
}

extern "C" void __fastcall CenterHeight(P view, void *)
{
    center(at<int>(view, 0x94c), at<float>(view, 0x944) - at<float>(view, 0x92c));
}

extern "C" void __fastcall MoveForward(P view, void *, float speed)
{
    rates(view).forward = preset(view).forward * speed;
}

extern "C" void __fastcall MoveSideways(P view, void *, float speed)
{
    rates(view).sideways = preset(view).sideways * speed;
}

// The original angular cap applies only to positive input.
extern "C" void __fastcall PitchView(P view, void *, float speed)
{
    at<int>(view, 0x948) = 0;
    rates(view).pitch = preset(view).pitch * (speed > 2.f ? 2.f : speed);
}

extern "C" void __fastcall TurnView(P view, void *, float speed)
{
    rates(view).turn = preset(view).turn * (speed > 2.f ? 2.f : speed);
}

extern "C" void __fastcall ChangeHeight(P view, void *, float speed)
{
    at<int>(view, 0x94c) = 0;
    rates(view).vertical = preset(view).vertical * speed;
}
}

extern "C" P __fastcall CreateRoomView(P view, void *)
{
    using views::invoke;
    view[8] = 0;
    memset(view+0x10c,0,20);
    P camera = views::allocate(1000);
    if (!camera) return nullptr;
    at<P>(view,0x118) = invoke<P>(0x50dd6a,camera);
    memset(view+0x928,0,0x28);
    at<float>(view,0x938) = -12.f;
    memset(view+0x954,0,20);
    invoke(0x4f845d,view,1);
    memset(view+0x97c,0,16);
    at<int>(view,0) = 1;
    at<int>(view,4) = 4;
    memset(view+0x124,0,2048);
    at<int>(view,0x994) = 0;
    at<int>(view,0x924) = 1;
    *game<P *>(0x5952fc) = nullptr;
    return view;
}

// A saved -1 component inherits the current value. Game coordinates are
// X,Z,Y in sixteenths, while the camera and listener use X,Y,Z.
extern "C" HRESULT __fastcall ApplyRoomPosition(P view, void *, P record)
{
    using views::invoke;
    if (!record) return E_INVALIDARG;
    auto assign = [&](int dest, int value, float scale) {
        if (value != -1) at<float>(view,dest) = value/scale;
    };
    assign(0x928,at<short>(record,0),16);
    assign(0x92c,at<short>(record,4),16);
    assign(0x930,at<short>(record,2),16);
    assign(0x944,at<short>(record,12),16);
    assign(0x934,at<short>(record,8),1);
    assign(0x938,at<short>(record,10),1);
    assign(0x940,at<int>(record,14),65535);
    assign(0x93c,at<int>(record,18),65535);
    P scene = at<P>(view,0x11c);
    if (scene) {
        if (P motion = at<P>(scene,0xc0)) invoke(0x511698,motion,at<short>(record,26));
        if (P floors = at<P>(scene,0xb4))
            at<P>(scene,0xb8) = invoke<P>(0x510fc1,floors,at<float>(view,0x940));
    }
    P camera = at<P>(view,0x118), mixer = gameAbi::slot(gameSlot::mixer);
    float position[] = {at<float>(view,0x928),at<float>(view,0x92c),at<float>(view,0x930)};
    float forward[] = {0,0,1}, up[] = {0,1,0};
    invoke(0x50d4ae,camera,position[0],position[1],position[2]);
    invoke(0x4f2a74,mixer,position,forward,up);
    invoke(0x4f1e1d,mixer,scene);
    constexpr double radians = 0.017453292522222223;
    invoke(0x50d586,camera,float(at<float>(view,0x934)*radians));
    invoke(0x50d705,camera,float(at<float>(view,0x938)*radians));
    return S_OK;
}
