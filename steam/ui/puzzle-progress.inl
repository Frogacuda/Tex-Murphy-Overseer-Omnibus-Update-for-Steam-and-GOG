#pragma pack(push, 1)
struct ProgressBadge {
    char prefix[0x84];
    int remaining;
};
struct ScoreCommand {
    char prefix[0x1278];
    ProgressBadge* badge;
    void handle(Window*, int);
};
struct WallCommand {
    char prefix[0x1a23];
    unsigned attempts;
    ProgressBadge* badge;
    void handle(Window*, int);
};
struct ScreenLayout {
    char prefix[0x10b4];
    struct Saved { unsigned elapsed, points[2]; } *saved;
    char gap[0x122b-0x10b8];
    unsigned points[2];
    char tail[0x1278-0x1233];
    ProgressBadge* badge;
    void ReadPlacement();
    void SetPlacement();
};
struct BoardAward {
    char prefix[0x121];
    unsigned id;
    char gap[0x10c8-0x125];
    Settings* control;
    char tail[5];
    unsigned value;
    void award();
};
struct PanelAward {
    char prefix[0x105];
    unsigned id;
    char gap[0x1b9-0x109];
    Settings* control;
    unsigned reserved, value;
    void award();
};
#pragma pack(pop)

void ScoreCommand::handle(Window* sender, int)
{
    int id = sender->GetID();
    if (id == 5000) {
        reinterpret_cast<StatusBadge*>(badge)->draw(0);
        if (badge->remaining) return;
    } else if (id != 1 && id != 2) return;
    reinterpret_cast<Dialog*>(this)->EndDialog(0);
}

void WallCommand::handle(Window* sender, int)
{
    int id = sender->GetID();
    if (id == 5000) {
        ++attempts;
        reinterpret_cast<StatusBadge*>(badge)->draw(0);
        if (badge->remaining) return;
    } else if (id != 1 && id != 2) return;
    reinterpret_cast<Dialog*>(this)->EndDialog(0);
}

// Saves store elapsed time. A save with one tick or less left restarts
// the countdown, matching the puzzle's retry behavior.
void ScreenLayout::ReadPlacement()
{
    reinterpret_cast<LargeStatusPanel*>(this)->restore();
    unsigned duration = scoreMode ? 120 : 180;
    int left = int(duration - saved->elapsed);
    badge->remaining = left > 1 ? left : int(duration);
    points[0] = saved->points[0];
    points[1] = saved->points[1];
}

void ScreenLayout::SetPlacement()
{
    reinterpret_cast<LargeStatusPanel*>(this)->save();
    saved->elapsed = (scoreMode ? 120u : 180u) - badge->remaining;
    saved->points[0] = points[0];
    saved->points[1] = points[1];
}

extern "C" GameFlagArray awardFlags;

static __forceinline void awardOnce(unsigned flag, Settings* control, unsigned points)
{
    if (scriptBytes[0] != 1 || awardFlags.contains(flag)) return;
    if (control) control->awardScore();
    gameScore += static_cast<unsigned short>(points);
    itemStateChanged = 1;
    awardFlags.set(flag);
}

void BoardAward::award() { awardOnce(id+32, control, value); }
void PanelAward::award() { awardOnce(id, control, value); }
