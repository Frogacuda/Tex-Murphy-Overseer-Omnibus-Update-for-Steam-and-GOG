namespace controls
{
// Arrows are secondary movement keys unless the player gives one an
// explicit assignment. Use the same movement code for either binding.
template<class Held>
void arrows(Keys &keys, Held held)
{
    constexpr unsigned char secondary[] = {VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT};
    constexpr int action[] = {0,1,7,8};
    for (int i=0;i<4;++i)
        if (held(secondary[i]) && std::find(keys.begin(),keys.end(),secondary[i]) == keys.end())
            keys[action[i]]=secondary[i];
}
struct Motion
{
    bool pending=false, pressed=false, lowering=false, moving=false, looking=false;
    POINT counts{}, absolute{};
    bool absoluteValid=false;
    void clearLook() { counts={}; absoluteValid=false; }
    void accumulate(const RAWMOUSE &mouse)
    {
        POINT delta{mouse.lLastX,mouse.lLastY};
        if (mouse.usFlags & MOUSE_MOVE_ABSOLUTE)
        {
            // Remote Desktop and tablets can send normalized coordinates.
            auto previous=absolute;
            absolute=delta;
            if (!absoluteValid) { absoluteValid=true; return; }
            bool desktop=(mouse.usFlags & MOUSE_VIRTUAL_DESKTOP)!=0;
            delta.x=MulDiv(absolute.x-previous.x,GetSystemMetrics(desktop?SM_CXVIRTUALSCREEN:SM_CXSCREEN),65535);
            delta.y=MulDiv(absolute.y-previous.y,GetSystemMetrics(desktop?SM_CYVIRTUALSCREEN:SM_CYSCREEN),65535);
        }
        else absoluteValid=false;
        counts.x=LONG(std::clamp<long long>(int64_t(counts.x)+delta.x,-100000,100000));
        counts.y=LONG(std::clamp<long long>(int64_t(counts.y)+delta.y,-100000,100000));
    }
    void reset()
    {
        *this={};
    }
    void height(P scene, unsigned ms, bool crouch, bool manual)
    {
        bool toggle=crouch && !pressed;
        pressed=crouch;
        if (manual) moving=false;
        if (manual || (!toggle && !moving)) return;

        // Measure eye height from the local floor, preserving room clearance.
        const float floorY=at<float>(scene,0x940), ceiling=at<float>(scene,0x93c);
        const float low=floorY+1.f;
        if (ceiling<low) { moving=false; return; }
        const float standing=std::clamp(at<float>(scene,0x944),low,ceiling);
        const float crouched=std::max(low,floorY+.30f*(standing-floorY));
        if (toggle)
        {
            lowering=moving ? !lowering : at<float>(scene,0x92c)>(crouched+standing)*.5f;
            moving=true;
        }
        if (!ms) return;
        const float target=lowering ? crouched : standing;
        float distance=target-at<float>(scene,0x92c);
        float speed=std::abs(at<float>(scene,0x978));
        at<int>(scene,0x94c)=0;
        float seconds=ms*.001f;
        if (std::abs(distance)<.0001f || speed==0) { moving=false; at<float>(scene,0x964)=0; return; }
        at<int>(scene,0x994)=1;
        at<float>(scene,0x964)=std::clamp(distance/seconds,-speed,speed);
    }
};
Motion motion;
RoomPause pause;

// A restored pose owns its height and pitch, even when the room and
// camera are reused. No old velocity or centering request belongs to it.
void stopCamera(P view)
{
    motion.pending=motion.moving=false;
    motion.clearLook();
    if (display) display->wheelDegrees=0;
    if (!view) return;
    game<gameAbi::Method<void>>(0x4f8114)(view);
    at<int>(view,0x948)=at<int>(view,0x94c)=at<int>(view,0x994)=0;
}

struct MenuPause {
    bool active=display && display->hasScene;
    MenuPause() {
        if (!active) return;
        pause.enter();
        // A hotkey can poll movement immediately before opening the menu.
        stopCamera(gameAbi::slot(gameSlot::scene));
    }
    ~MenuPause() {
        if (!active) return;
        pause.leave(GetAsyncKeyState);
        if (display) display->wheelDegrees=0;
    }
};
}
METHOD RoomRightDown(P root, void *, int x, int y);
namespace {
void rawLook(const RAWMOUSE &mouse, Display &d)
{
    using namespace controls;
    if (!controls::pause.depth && motion.looking && !d.inactive && d.roomInput() && current().modern && motionEnabled())
        motion.accumulate(mouse);
    else motion.clearLook();
}
bool controlKey(UINT msg, WPARAM key, LPARAM flags, Display &d)
{
    using namespace controls;
    if (msg==WM_KILLFOCUS)
    {
        motion.pending=false; motion.clearLook();
        return false;
    }
    bool repeat = (flags & (1L<<30)) != 0;
    controls::pause.keyDown(unsigned(key),repeat);
    if (controls::pause.depth || !d.roomInput() || !motionEnabled() || !current().modern)
        return false;
    if (key && key==current().keys[movementToggle])
    {
        POINT p{};
        if (!repeat && GetCursorPos(&p) && ScreenToClient(d.window,&p))
        {
            p=d.logical(p);
            RoomRightDown(gameAbi::slot(gameSlot::rootView),nullptr,p.x,p.y);
        }
        return true;
    }
    if (!repeat && key==current().keys[4])
        motion.pending=true;
    return false;
}
}
namespace controls {
bool down(int key) { return pause.held(key,GetAsyncKeyState(key)); }

void look(P scene, unsigned ms, LONG dx, LONG dy)
{
    if (!ms || (!dx && !dy)) return;
    // Mouse travel is angular displacement. Convert once to the velocity
    // consumed by the retail tick, independent of the current walk preset.
    const float sensitivity=.084f*current().sensitivity/100.f;
    if (current().invertY) dy=-dy;
    float seconds=ms*.001f;
    auto &yaw=at<float>(scene,0x960), &pitch=at<float>(scene,0x95c);
    // Ask the room loop to clear these one-tick velocities after integration.
    at<int>(scene,0x994)=1;
    yaw-=dx*sensitivity/seconds;
    if (dy)
    {
        float angle=at<float>(scene,0x938);
        if (at<int>(scene,0x948)) pitch=0;
        at<int>(scene,0x948)=0;
        pitch=std::clamp(pitch*seconds-dy*sensitivity,-90.f-angle,90.f-angle)/seconds;
    }
}
void tick(P scene, unsigned ms, Display &d)
{
    P root=gameAbi::slot(gameSlot::rootView);
    if (pause.depth || !root || !motionEnabled() || !d.roomInput() || GetForegroundWindow()!=d.window)
    {
        motion.pending=false; motion.clearLook();
        return;
    }
    auto &keys=current().keys;
    motion.height(scene,ms,motion.pending || down(keys[4]),down(keys[2])||down(keys[3]));
    motion.pending=false;
    if (!motion.looking || !at<int>(root,0x98))
    {
        motion.looking=false; motion.clearLook();
        return;
    }
    if (!ms) return;
    const auto delta=motion.counts;
    motion.counts={};
    look(scene,ms,delta.x,delta.y);
}
}
METHOD NavBindings(P profile, void *, P keys)
try
{
    auto &layout=controls::current();
    if (layout.modern) memcpy(keys,layout.keys.data(),layout.keys.size());
    else game<gameAbi::Method<void,P>>(0x446526)(profile,keys);
    return 0;
}
OV_FAILURE(0)
METHOD MotionBindings(P profile, void *, P keys)
try
{
    NavBindings(profile,nullptr,keys);
    if (controls::current().modern)
    {
        auto active=controls::current().keys;
        controls::arrows(active,controls::down);
        active[4]=0; // Crouch is edge-triggered instead of continuous descent.
        memcpy(keys,active.data(),active.size());
    }
    return 0;
}
OV_FAILURE(0)
METHOD RoomRightDown(P root, void *, int x, int y)
try
{
    auto &m=controls::motion;
    if (controls::current().modern && at<int>(root,0x98))
    {
        game<gameAbi::Method<void,int,int>>(0x41df88)(root,x,y);
        m.looking=false; m.clearLook();
        return 0;
    }
    game<gameAbi::Method<void,int,int>>(0x41ddbe)(root,x,y);
    m.looking=controls::current().modern && at<int>(root,0x98);
    m.clearLook();
    return 0;
}
OV_FAILURE(0)
METHOD RoomRightUp(P root, void *, int x, int y)
try
{
    if (!controls::current().modern)
        game<gameAbi::Method<void,int,int>>(0x41df88)(root,x,y);
    return 0;
}
OV_FAILURE(0)
METHOD RoomPointer(P root, void *, int x, int y)
try
{
    if (!controls::current().modern || !at<int>(root,0x98))
        game<gameAbi::Method<void,int,int>>(0x41e084)(root,x,y);
    return 0;
}
OV_FAILURE(0)
