// A scene header embeds four variable-length lists separated by sentinels.
// The count excludes the terminator, but the in-memory copy includes it.
#pragma pack(push, 1)
class PackedSceneLists {
    using Byte = unsigned char;
    Byte reserved[0x2e];
    int countWord;
    short words[255];
    int countFirst;
    Byte first[110];
    int countSecond;
    Byte second[80];
    int countThird;
    Byte third[80];

    template<class T>
    static __forceinline T* read(T* input, T* output, int& count)
    {
        count = 0;
        while ((*output++ = *input++) != static_cast<T>(-1)) ++count;
        return input;
    }

public:
    short* ReadWord(short*);
    Byte* ReadFirstByte(Byte*);
    Byte* ReadSecondByte(Byte*);
    Byte* ReadThirdByte(Byte*);
    int GetWord(int);
    int GetFirstByte(int);
    int GetSecondByte(int);
    int GetThirdByte(int);
};
#pragma pack(pop)
static_assert(sizeof(PackedSceneLists) == 0x34a);

short* PackedSceneLists::ReadWord(short* input) { return read(input, words, countWord); }
unsigned char* PackedSceneLists::ReadFirstByte(Byte* input) { return read(input, first, countFirst); }
unsigned char* PackedSceneLists::ReadSecondByte(Byte* input) { return read(input, second, countSecond); }
unsigned char* PackedSceneLists::ReadThirdByte(Byte* input) { return read(input, third, countThird); }

// The signed word reader treats -2 as missing. Byte reads are zero extended,
// so 0xfe remains a valid value on those paths.
int PackedSceneLists::GetWord(int i) { return unsigned(i) >= unsigned(countWord) || words[i] == -2 ? -1 : words[i]; }
int PackedSceneLists::GetFirstByte(int i) { return unsigned(i) >= unsigned(countFirst) ? -1 : first[i]; }
int PackedSceneLists::GetSecondByte(int i) { return unsigned(i) >= unsigned(countSecond) ? -1 : second[i]; }
int PackedSceneLists::GetThirdByte(int i) { return unsigned(i) >= unsigned(countThird) ? -1 : third[i]; }

class SceneTrack {
    struct Model {
        char reserved[0x90];
        int frame;
        char reserved94[0x14];
        int frameCount;
    };
    int frame;
    Model* model;
    char reserved08[12];
    int playing;
    char reserved18[16];
    int frameCount;
public:
    int GetFrameCount();
    int GetFrame();
    void SetFrame(int);
    void Stop();
};

int SceneTrack::GetFrameCount() { return frameCount; }
int SceneTrack::GetFrame() { return frame; }
void SceneTrack::Stop() { playing = 0; }

void SceneTrack::SetFrame(int requested)
{
    if (requested < 0 || !model || model->frameCount <= 0) return;
    playing = 0;
    const int last = model->frameCount - 1;
    frame = requested > last ? last : requested;
    model->frame = frame;
}

// The original copies raw matrix entries. Loading a signaling NaN through
// x87 changes its payload, even when no arithmetic is requested.
extern "C" void* __cdecl memcpy(void*, const void*, unsigned);
#pragma intrinsic(memcpy)
class SceneCamera {
    char reserved[0x20];
    float view[4][4], world[4][4];
public:
    void GetPosition(float*, float*, float*);
    void GetViewPosition(float*, float*, float*);
    void GetWorldAxisY(float*);
    void GetWorldAxisZ(float*);
};

void SceneCamera::GetPosition(float* x, float* y, float* z)
{
    memcpy(x, &world[3][0], sizeof(float));
    memcpy(y, &world[3][1], sizeof(float));
    memcpy(z, &world[3][2], sizeof(float));
}

void SceneCamera::GetViewPosition(float* x, float* y, float* z)
{
    memcpy(x, &view[3][0], sizeof(float));
    memcpy(y, &view[3][1], sizeof(float));
    memcpy(z, &view[3][2], sizeof(float));
}

void SceneCamera::GetWorldAxisY(float* axis)
{
    memcpy(axis, world[1], 3 * sizeof(float));
}

void SceneCamera::GetWorldAxisZ(float* axis)
{
    memcpy(axis, world[2], 3 * sizeof(float));
}

struct WalkAngle { void Choose(int,int,int*,int*); };

// Eight compass directions, clockwise from north. The second output
// tells the walker which neighboring direction approaches the target.
void WalkAngle::Choose(int dx,int dy,int* direction,int* step)
{
    *step=1;
    if (!dx) { *direction=dy>0 ? 4 : 0; return; }
    if (!dy) { *direction=dx>0 ? 2 : 6; return; }

    const int x=dx<0 ? int(0u-unsigned(dx)) : dx;
    const int y=dy<0 ? int(0u-unsigned(dy)) : dy;
    const bool sameSign=(dx<0)==(dy<0);
    if (y/2>=x) {
        *direction=dy>0 ? 4 : 0;
        if (sameSign) *step=-1;
    } else if (x/2>=y) {
        *direction=dx>0 ? 2 : 6;
        if (!sameSign) *step=-1;
    } else {
        *direction=dx>0 ? (dy>0 ? 3 : 1) : (dy>0 ? 5 : 7);
        if (sameSign ? x>y : y>x) *step=-1;
    }
}
