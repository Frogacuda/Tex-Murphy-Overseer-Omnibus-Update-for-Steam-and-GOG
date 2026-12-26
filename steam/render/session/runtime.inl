// Recovered client fields shared with dialogue, skip and subtitle code.
// Playback has one clock and one presenter. No device or window negotiation.
// The restaurant reel's DVD captions use a different timebase from the
// movie. Map each spoken onset (including deliberate clears) to its original
// cue so the game keeps its own translations, colours and line wrapping.
// Store cue boundaries in the same 180 kHz source ticks as picture PTS.
struct DialogueCue { int sourceTicks, trackMs; };
constexpr DialogueCue restaurant[] = {
    {0,1}, {1027026,5341}, {1199999,6142}, {1369368,7077}, {3117114,16158}, {3729726,19096},
    {5153148,26708}, {5639634,28978}, {6072066,30714}, {6666660,34186}, {8945937,45136},
    {9261252,46471}, {9387378,47673}, {9621612,48742},
    // French cue 14 starts at 54347, English and German at 52347.
    // Both fall before the shared next cue at 54484.
    {10270260,54347}, {10774764,54484},
    {11891880,60360}, {12162150,62897}, {13171158,66235}, {13963950,70909}, {14468454,73714},
    {16108092,81325}, {17261244,87068}, {17981964,90940}, {18540522,93745}, {20468448,103359},
    {20936916,105763}, {21261240,107232}, {21684663,109502}, {22270248,112440},
    {24234210,122322}, {24720696,124993}, {25585560,128732}, {26072046,131670},
    {26522496,133940}, {27666639,139549}, {28153125,141685}, {29468439,148229},
    {29846817,150232}, {30882852,155307}, {31522491,158511}, {32324292,162651},
    {36594558,184018}, {37828791,190428}, {38846808,195369}, {39558519,199108},
    {39981942,200977}, {43792749,220341}, {44108064,221275}, {44387343,222744},
    {45144099,227285}, {47459412,238903}, {48072024,242241}, {48774726,245580},
    {49477428,248918}, {51540489,259201}, {53108055,267080}, {53270217,267747}
};
constexpr int restaurantTime(int64_t position)
{
    int result = 0;
    for (const auto &cue : restaurant)
    {
        if (position < cue.sourceTicks)
            break;
        result = cue.trackMs;
    }
    return result;
}
// The player already advances in DVD source ticks at the playback speed.
// Convert only the optional real-time device delay into that clock.
constexpr int captionTime(int64_t position, float scale, int delay, bool restaurantReel)
{
    if (restaurantReel)
        return restaurantTime(position);
    const int64_t ticks = position * 1000 - int64_t(delay) * dvd::wallRate;
    const double sourceMs = double(std::max<int64_t>(0, ticks)) / dvd::rate;
    return int(sourceMs * scale);
}
static_assert(captionTime(100 * dvd::rate, 1.f, 0, false) == 100000);
static_assert(captionTime(100 * dvd::rate + dvd::wallRate, 0.91f, 1000, false) == 91000);
static_assert(captionTime(0, 1.287f, 100, false) == 0);

template<class Draw>
bool advanceCaptions(P sequence, int time, Draw draw)
{
    auto &last = at<int>(sequence, 0x88);
    auto &current = at<P>(sequence, 0x94);
    auto &index = at<int>(sequence, 0x9c);
    if (time == last) return false;
    P previous = current;
    if (time < last)
    {
        // The original selector only scans forward. Restart its search
        // without releasing the loaded text or the caption surface.
        last = index = -1;
        current = nullptr;
    }
    else if (current && index >= 0)
    {
        // Avoid a WinMan paint transaction on every movie wake. Records
        // are variable length and their second word is the cue timestamp.
        if (index + 1 >= at<int>(sequence, 0x98) ||
            time < at<int>(current + at<int>(current, 0), 4))
            return false;
    }
    draw(sequence, time);
    return previous != current;
}

// All caption multipliers are track seconds per DVD source second.
float captionSourceRate(const char *file, float fallback)
{
    static constexpr struct { const char *name; float rate; } corrections[] = {
        {"C01.012", 0.91f},
        {"C01.013", 0.91f},
        {"C01.020", 0.91f},
        {"C01.021", 0.91f},
        {"C01.022", 1.287f},
        {"C03.000", 0.91f},
        {"C03.002", 0.91f},
        {"C03.038", 0.91f},
        {"C03.039", 0.91f},
        {"C04.022", 0.99f},
        {"C04.027", 0.99f},
        {"C04.030", 0.99f},
        {"C04.032", 0.91f},
        {"C05.013", 0.91f},
        {"C06.008", 0.99f},
        {"C06.009", 0.99f},
        {"C06.020", 0.99f},
        {"C07.041", 0.91f},
        {"C08.028", 0.91f},
        {"C09.008", 0.91f},
        {"C09.009", 0.91f},
        {"C09.010", 0.91f},
        {"C09.011", 0.91f},
        {"C09.012", 0.91f},
        {"C09.013", 0.91f},
        {"C11.026", 0.99f},
        {"C13.003", 0.99f},
        {"C13.007", 0.99f},
        {"C13.008", 0.99f},
        {"C13.009", 0.91f},
        {"C13.010", 0.99f},
        {"C13.011", 0.91f},
        {"C14.016", 0.99f},
        {"C14.020", 0.91f},
        {"C18.000", 0.91f},
        {"C22.000", 0.91f},
        {"C24.000", 0.91f},
        {"C26.000", 1.287f},
        {"C26.002", 1.287f},
        {"C28.000", 0.91f},
        {"C34.000", 0.906f},
        {"C36.000", 1.287f},
        {"C39.000", 0.91f},
        {"C40.000", 0.91f},
        {"C43.000", 0.91f},
        {"C44.000", 0.986667f},
        {"C47.000", 1.287f},
        {"C47.001", 0.91f},
        {"C47.007", 0.91f},
        {"C47.008", 0.91f},
        {"C47.009", 0.99f},
        {"C47.010", 0.91f},
        {"C47.013", 0.99f},
        {"C47.016", 0.91f},
        {"C47.027", 0.91f},
        {"C47.032", 1.287f}, // The edit ends after cue 57.
        {"C47.033", 1.287f},
        {"C47.035", 0.91f},
        {"C50.000", 0.91f},
        {"C51.001", 1.287f},
        {"C51.002", 1.287f},
        {"C51.006", 1.287f},
        {"C52.000", 0.91f},
        {"C53.000", 0.91f},
        {"C54.000", 1.287f},
        {"C60.000", 0.91f},
        {"EXAM.093", 0.91f},
        {"R06.030", 0.99f},
        {"R06.031", 0.99f},
        {"R06.032", 0.99f},
        {"R09.003", 0.91f},
        {"R12.023", 0.99f},
        {"R15.026", 0.91f},
        {"R17.029", 1.287f},
        {"R34.024", 0.91f},
        {"R35.016", 0.91f},
        {"TUTORIAL.VOB", 0.91f},
    };
    if (file)
        for (const auto &entry : corrections)
            if (!_stricmp(file, entry.name)) return entry.rate;
    return fallback;
}

bool Display::syncCaptions()
{
    if (!movieDialog || !player || menu || still || inactive || changingFocus ||
        player->mode() != 0x20e || at<int>(movieDialog, 0x27a))
        return false;
    P sequence = movieDialog + 0x105;
    P settings = gameAbi::slot(gameSlot::settings);
    if (!settings || !gameView::preferences(settings).subtitles || !at<int>(sequence, 0) ||
        !at<P>(sequence, 0x90) || at<int>(sequence, 0x98) <= 0)
        return false;
    const auto path = reinterpret_cast<const char *>(sequence + 8);
    const char *file = dvd::fileName(path);
    bool special = !_stricmp(file, "C41.000") && at<int>(sequence, 0x98) == int(std::size(restaurant));
    int delay = (at<unsigned char>(settings, 0x1d4) & 2) ? at<int>(settings, 0x20c) : 0;
    const float sourceRate = captionSourceRate(file, at<float>(movieDialog, 0x29a));
    int time = captionTime(player->now(), sourceRate, delay, special);
    drawingCaptions = true;
    bool changed = advanceCaptions(sequence, time, [&](P seq, int t) {
        subtitles.clear();
        game<gameAbi::Method<void, int>>(0x48e66e)(seq, t);
    });
    drawingCaptions = false;
    if (changed)
        report("DVD caption movie=%lld track=%d index=%d", player->now()*1000/dvd::wallRate,
               time, at<int>(sequence, 0x9c));
    return changed;
}

// The dialog owns the caption sequence. It is valid only for the
// duration of the modal call, including its original time-zero paint.
METHOD MovieDialog(P dialog)
try
{
    auto owner = display.get();
    P previous = owner ? owner->movieDialog : nullptr;
    SubtitleLayer previousText;
    if (owner)
    {
        std::swap(previousText, owner->subtitles);
        owner->movieDialog = dialog;
    }
    int result = game<gameAbi::Method<int>>(gameEntry::runModalDialog)(dialog);
    if (owner && display.get() == owner)
    {
        owner->movieDialog = previous;
        std::swap(previousText, owner->subtitles);
    }
    return result;
}
OV_FAILURE(0)
METHOD ClipOpen(P c, void *, int type, char *path, HWND owner, int x, int y, int w, int h, int options, int flags)
try
{
    if (!path || strnlen(path, 128) >= 128)
        return 0;
    memmove(c, path, strlen(path) + 1);
    at<int>(c, 0x84) = type ? type : 6;
    at<HWND>(c, 0x92) = owner;
    at<RECT>(c, 0x96) = {x, y, w < 0 ? 720 : w, h < 0 ? 480 : h};
    at<RECT>(c, 0xa6) = {0, 0, 720, 480};
    at<int>(c, 0xb6) = 1;
    at<int>(c, 0xce) = 0;
    at<int>(c, 0xd2) = options;
    at<int>(c, 0xd6) = flags;
    auto error = MovieOpen(reinterpret_cast<char *>(c));
    at<int>(c, 0x80) = error;
    at<int>(c, 0x88) = at<short>(c, 0x8c) = error ? 0 : 1;
    return !error;
}
OV_FAILURE(0)
METHOD ClipReopen(P c)
try
{
    auto r = at<RECT>(c, 0x96);
    return ClipOpen(c, nullptr, at<int>(c, 0x84), reinterpret_cast<char *>(c), at<HWND>(c, 0x92), r.left, r.top,
                    r.right, r.bottom, at<int>(c, 0xd2), at<int>(c, 0xd6));
}
OV_FAILURE(0)
METHOD ClipClose(P c)
try
{
    bool open = at<short>(c, 0x8c) != 0;
    if (open)
        MovieClose();
    at<int>(c, 0x88) = at<int>(c, 0xba) = at<short>(c, 0x8c) = 0;
    return open;
}
OV_FAILURE(0)
METHOD ClipRun(P c, void *, int)
try
{
    auto error = MovieRun();
    at<int>(c, 0x80) = error;
    if (!error)
        at<int>(c, 0x88) = 2;
    return !error;
}
OV_FAILURE(0)
METHOD ClipPause(P c, void *, int)
try
{
    auto error = MoviePause();
    at<int>(c, 0x80) = error;
    if (!error)
        at<int>(c, 0x88) = 3;
    return !error;
}
OV_FAILURE(0)
METHOD ClipDone(P c)
try
{
    LONG mode = 0;
    at<int>(c, 0x80) = MoviePoll(&mode);
    return mode == 0x20d;
}
OV_FAILURE(0)
METHOD ClipVolume(P c, void *, int level)
try
{
    at<int>(c, 0x80) = MovieVolume(level);
    return !at<int>(c, 0x80);
}
OV_FAILURE(0)
METHOD ClipWindow(P c, void *, int)
try
{
    at<int>(c, 0xba) = 1;
    return 1;
}
OV_FAILURE(0)
METHOD ClipRect(P c, void *, int x, int y, int w, int h)
try
{
    at<RECT>(c, 0x96) = {x, y, w, h};
    return 1;
}
OV_FAILURE(0)
METHOD ClipFrame(P, void *, int)
try
{
    return display && display->player ? int(display->player->now() / 6006) : -1;
}
OV_FAILURE(0)
METHOD ClipTime(P, void *, int)
try
{
    return display && display->player ? int(display->player->now() / 180) : -1;
}
OV_FAILURE(0)
METHOD ClipPlayAt(P c, void *, unsigned time, int notify)
try
{
    if (MovieSeek(time, 1))
        return 0;
    return ClipRun(c, nullptr, notify);
}
OV_FAILURE(0)
METHOD MediaSetup(P state)
try
{
    // The Steam depot contains local DVD streams only.
    at<int>(state, 0) = 1;
    at<int>(state, 4) = 0;
    at<int>(state, 0x10) = 1;
    at<int>(state, 0x14) = 1;
    at<int>(state, 0x18) = 0;
    return int(state);
}
OV_FAILURE(0)
METHOD RasterCreate(P r, void *, P video, int)
try
{
    memset(r, 0, 0x3084);
    at<P>(r, 0) = game<P>(0x52f2c0);
    at<P>(r, 0x164) = video;
    at<unsigned>(r, 0x307c) = at<unsigned>(r, 0x3080) = 512;
    return int(r);
}
OV_FAILURE(0)
METHOD RasterDestroy(P r)
try
{
    ClearMaps(r);
    return 0;
}
OV_FAILURE(0)
struct TriangleRun
{
    unsigned handle, count;
};
METHOD DrawRuns(P, void *, const Vertex *v, int, const TriangleRun *runs, int, int, int count)
try
{
    if (!display || count < 0 || count > 50000 || (count && (!v || !runs)))
        return E_INVALIDARG;
    auto &d = *display;
    auto &g = d.gpu;
    g.submission.clear();
    unsigned remaining = 50000;
    for (int i = 0; i < count; i++)
    {
        auto run = runs[i];
        if (run.count > remaining || run.handle >= 256)
            return E_INVALIDARG;
        remaining -= run.count;
        for (unsigned j = 0; j < run.count; j++, v += 3)
            g.triangles(v, 3, run.handle, repeatAxes(v[0].u,v[0].v) |
                        repeatAxes(v[1].u,v[1].v) | repeatAxes(v[2].u,v[2].v));
    }
    g.draw(d.camera);
    return 0;
}
OV_FAILURE(E_FAIL)
