namespace walking {
using views::invoke;
static Vec add(Vec a,Vec b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
static float radians(float angle) { return float(angle*0.017453292522222223); }
static void position(P camera,Vec &p) { invoke(0x50d50b,camera,&p.x,&p.y,&p.z); }

static void travel(P view,P camera,Vec &p,float across,float ahead) {
    P scene=at<P>(view,0x11c);
    Vec local{across,0,ahead}, delta{};
    game<Vec *(__cdecl *)(Vec *,const Vec *,P)>(0x5129d6)(&delta,&local,camera+0xa0);
    bool collisions=*game<int *>(0x53e9ec)!=0 && scene;
    if (collisions && at<P>(scene,0xb8)) {
        P plane=at<P>(scene,0xb8);
        Vec motion{},tangent{};
        WalkSweep(plane,nullptr,&motion,p,delta,&tangent);
        if (tangent.x || tangent.z) {
            Vec extra{},unused{};
            invoke<Vec *>(0x51086f,plane,&extra,add(p,motion),tangent,&unused);
            motion=add(motion,extra);
        }
        delta=motion;
    }
    Vec next=add(p,delta);
    if (collisions && at<int>(scene,0xc4)) {
        float &floor=at<float>(view,0x940);
        float change=invoke<float>(0x5113d7,at<P>(scene,0xc0),&floor,&at<float>(view,0x93c),
                                   &at<float>(view,0x944),p,next);
        if (change) {
            next.y+=change;
            if (at<P>(scene,0xb8)) at<P>(scene,0xb8)=invoke<P>(0x510fc1,at<P>(scene,0xb4),floor);
        }
    }
    p=next;
    invoke(0x50d46a,camera,p.x,p.y,p.z);
}

extern "C" void __fastcall StepCamera(P view,void *,unsigned ms) {
    P camera=at<P>(view,0x118);
    auto &stored=at<Vec>(view,0x928);
    auto &pitch=at<float>(view,0x938), &yaw=at<float>(view,0x934);
    auto &target=at<float>(view,0x944);
    auto &lifting=at<int>(view,0x94c), &centering=at<int>(view,0x948);
    auto &lift=at<float>(view,0x964), &tilt=at<float>(view,0x95c);
    constexpr float neutral=-12.f;
    auto reached=[](int direction,float distance) {
        return direction>0 ? distance<0 : distance>0;
    };
    if (lifting) {
        float distance=target-stored.y;
        if (reached(lifting,distance)) {
            stored.y=target;
            invoke(0x50d46a,camera,stored.x,stored.y,stored.z);
            lift=0; lifting=0;
        } else {
            lift=at<float>(view,0x978);
            if (std::abs(distance)<1) lift*=0.5f;
            if (distance<0) lift=-lift;
        }
    }
    if (centering) {
        float distance=neutral-pitch;
        if (reached(centering,distance)) {
            invoke(0x50d4ae,camera,stored.x,stored.y,stored.z);
            invoke(0x50d586,camera,radians(yaw));
            pitch=neutral;
            invoke(0x50d705,camera,radians(pitch));
            tilt=0; centering=0;
        } else {
            tilt=at<float>(view,0x970);
            if (std::abs(distance)<10) tilt*=0.5f;
            if (distance<0) tilt=-tilt;
        }
    }
    for (int i=0;i<5;++i) {
        auto &speed=at<float>(view,0x968+4*i);
        speed=(std::min)(speed,3.f*game<float *>(0x55f1c8)[i]);
    }
    const float seconds=ms/1000.f;
    float ahead=at<float>(view,0x954)*seconds, across=at<float>(view,0x958)*seconds;
    float dp=tilt*seconds, dyaw=at<float>(view,0x960)*seconds, dy=lift*seconds;
    Vec p{};
    position(camera,p);
    if (ahead || across) travel(view,camera,p,across,ahead);
    float proposed=pitch+dp;
    if (proposed>90 || proposed< -90) dp=0;
    if (centering && ((pitch>=neutral)!=(proposed>=neutral))) {
        dp=neutral-pitch;
        centering=0; tilt=0;
    }
    invoke(0x50d705,camera,radians(dp));
    invoke(0x50d586,camera,radians(dyaw));
    if (lifting && ((p.y>=target)!=(p.y+dy>=target))) {
        dy=target-p.y;
        lifting=0; lift=0;
    }
    if (!*game<int *>(0x53e9ec) || (p.y+dy>=at<float>(view,0x940)+1 && p.y+dy<=at<float>(view,0x93c)))
        invoke(0x50d94b,camera,dy);
    position(camera,stored);
    pitch+=dp;
    yaw+=dyaw;
    if (yaw>=360) yaw-=360;
    else if (yaw<0) yaw+=360;
}
}
