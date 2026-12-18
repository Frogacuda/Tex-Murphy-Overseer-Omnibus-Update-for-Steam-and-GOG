extern "C" { extern int firstPoses[][3],secondPoses[][3]; }
struct PoseController {
    void stop(ActorPose*);
    void move(ActorPose*,int);
};
void PoseController::move(ActorPose* pose,int offset)
{
    int mode=pose->pose;
    if (mode==1) stop(pose);
    else if (mode) return;
    auto* frames=pose->variant ? secondPoses : firstPoses;
    pose->frame=mode ? frames[pose->index][0] : 1;
    pose->offset=offset;
    pose->flags|=2;
}

struct SourcePoint { int x,y,z; };
struct PositionLookup { void lookup(int,SourcePoint*); };
struct SourceChannel {
    struct Output {
        struct Ops {
            void* prefix[16];
            int (__stdcall* position)(Output*,SourcePoint*);
        } *ops;
    };
    struct Binding { int prefix[14],index; };
    char reserved[0x40a4];
    int playing;
    unsigned char* flags;
    Binding* binding;
    char gap[0x18];
    Output* output;
};
struct SceneChannels {
    int prefix[3];
    SourceChannel* channels[10];
    void update(PositionLookup*);
};
void SceneChannels::update(PositionLookup* scene)
{
    for (auto* channel:channels) {
        if (!channel || channel->playing!=1 || !(*channel->flags&2)) continue;
        int index=channel->binding->index;
        if (index==-1) continue;
        SourcePoint point;
        scene->lookup(index,&point);
        auto* output=channel->output;
        output->ops->position(output,&point);
    }
}
