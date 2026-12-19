// Native DVD player lifecycle.
extern "C" LONG WINAPI MovieClose()
try
{
    if (display)
    {
        display->retain();
        display->movie = {};
        display->player.reset();
    }
    return 0;
}
OV_FAILURE(1)
extern "C" LONG WINAPI MovieOpen(char *path)
try
{
    if (!display || !path || display->w < 720 || display->h < 480)
        return 1;
    MovieClose();
    auto &d = *display;
    const char *file = path;
    for (auto p = path; *p; p++)
        if (*p == '/' || *p == '\\')
            file = p + 1;
    d.movie.full = _stricmp(file, "TUTORIAL.VOB") == 0;
    auto player = std::make_unique<dvd::Stream>();
    player->open(path);
    d.player = std::move(player);
    report("DVD open %s", file);
    return 0;
}
catch (const std::exception &e)
{
    report("DVD open failed: %s", e.what());
    return 1;
}
OV_FAILURE(1)
extern "C" LONG WINAPI MovieRun()
try
{
    if (!display || !display->player)
        return 1;
    if (!display->movie.active || display->still)
    {
        display->roomUI = false;
        display->resetBackdrop();
        std::fill(display->primary.begin(), display->primary.end(), transparent);
    }
    display->player->run();
    display->pulse.start(display->window);
    display->movie.active = true;
    display->nextIdleReset = 0;
    display->movieProgress();
    display->player->tick();
    display->captureFilm();
    display->inFrame = false;
    return 0;
}
catch (const std::exception &e)
{
    report("DVD run failed: %s", e.what());
    MovieClose();
    return 1;
}
OV_FAILURE(1)
extern "C" LONG WINAPI MoviePause()
try
{
    if (display && display->player)
    {
        display->pulse.stop();
        display->player->pause();
    }
    return 0;
}
OV_FAILURE(1)
extern "C" LONG WINAPI MoviePoll(LONG *mode)
try
{
    if (!mode)
        return E_POINTER;
    if (display && display->movie.active)
        display->pump();
    *mode = display && display->player ? display->player->mode() : 0x20d;
    return 0;
}
OV_FAILURE(1)
extern "C" LONG WINAPI MovieVolume(long v)
try
{
    if (display && display->player)
        display->player->volume(v);
    return 0;
}
OV_FAILURE(1)
extern "C" LONG WINAPI MovieSeek(DWORD value, int format)
try
{
    if (!display || !display->player)
        return 1;
    int64_t t = format ? int64_t(value) * 180
                       : ((value & 255) * 60 + ((value >> 8) & 255)) * int64_t(dvd::rate) +
                             ((value >> 16) & 255) * int64_t(6006);
    display->player->seek(t);
    return 0;
}
catch (const std::exception &e)
{
    report("DVD seek failed: %s", e.what());
    return 1;
}
OV_FAILURE(1)
