#pragma pack(push, 1)
struct CueSequence {
    char prefix[0x157f];
    unsigned step;
    unsigned char enabled;
    void advance(unsigned expected);
};

struct SceneItems {
    struct Ops {
        void* prefix[0xf4/4];
        void (__thiscall* refresh)(SceneItems*);
    } *ops;
    char reserved[0x4db-4];
    int level;
    char gap[0x574-0x4df];
    int x,y;
    char pad[0x5b8-0x57c];
    PathActor actors[15];
    void marker(int,int,int);
    void draw(PathActor*,int);
    void change(int);
    void render();
    void step();
    void Visit();
    void visitActor(PathActor*);
    void advance(PathActor*);
    void follow(PathActor*);
    int locate(int,int,int*,unsigned char*);
};
static_assert(sizeof(PathActor) == 0x60);

struct PositionHistory {
    char prefix[0x4db];
    int level;
    char gap[0x52b - 0x4df];
    unsigned delay;
    int count;
    unsigned char sampling;
    struct SamplePoint { unsigned x, y, z; } points[4];
    void sample(unsigned, unsigned, unsigned);
};

struct NamedEntry {
    unsigned char enabled;
    char name[96];
    char kind;
    char data[158];
    void Init(char*, char);
    void setState(int);
};

struct RowFocus {
    char prefix[0x5f9];
    int current;
    void highlight(int, int);
    void select(int);
};

#pragma pack(pop)

void CueSequence::advance(unsigned expected)
{
    unsigned previous = step++;
    if (!enabled) return;
    if (previous == expected) playScriptCue(step + 0x270);
    else enabled = 0;
}

void SceneItems::Visit()
{
    for (auto& actor : actors)
        if ((actor.flags & 3) == 1 && level >= 0) visitActor(&actor);
}

void PositionHistory::sample(unsigned x, unsigned y, unsigned z)
{
    if (level == -1) {
        sampling = 0;
        count = 0;
        delay = 1;
        return;
    }
    --delay;
    if (level || (sampling && int(delay) > 0)) return;
    if (count == 4) {
        moveItemBytes(points, points + 1, 3 * sizeof(SamplePoint));
        --count;
    }
    points[count++] = { x, y, z };
    sampling = 1;
    delay = 100;
}

void PanelSelection::hover(int x, int y)
{
    reinterpret_cast<ItemSelection*>(this)->hit(x, y);
    if (hoverSlot == -1) return;
    int id = rowIds[hoverSlot];
    if (id == -1 || id == selection) return;
    selection = id;
    refresh(1, -1);
}

void NamedEntry::Init(char* source, char type)
{
    auto* bytes = reinterpret_cast<volatile unsigned char*>(this);
    for (unsigned i = 0; i < sizeof(*this); ++i) bytes[i] = 0;
    enabled = 1;
    if (source) {
        char* out = reinterpret_cast<char*>(this) + 1;
        while ((*out++ = *source++) != 0) {}
    }
    kind = type;
    setState(0);
}

void RowFocus::select(int next)
{
    if (current == next) return;
    if (current >= 0) highlight(current, 0);
    current = next;
    if (current >= 0) highlight(next, 1);
}
