METHOD InfoInit(P dialog)
try
{
    auto canvas = at<P>(gameAbi::slot(gameSlot::windows), 0x1c);
    int w = 1 + abs(at<int>(dialog, 0x1c) - at<int>(dialog, 0x14));
    int h = 1 + abs(at<int>(dialog, 0x20) - at<int>(dialog, 0x18));
    auto move = at<gameAbi::Method<void, int, int>>(at<P>(dialog, 0), 0xbc);
    move(dialog, (at<int>(canvas, 8) - w) / 2, (at<int>(canvas, 12) - h) / 2);
    return 0;
}
OV_FAILURE(0)
METHOD VideoInit(P dialog)
try
{
    InfoInit(dialog);
    sliderImages();
    if (auto slider = item(dialog, 2600))
    {
        game<gameAbi::Method<void, int, int, int>>(0x4dc510)(slider, 0, 109, 10);
        if (sliderArt[0] && sliderArt[1] && sliderArt[2] && sliderArt[3])
            game<gameAbi::Method<void, P, int, P, int, P, int, P, int>>(0x4df464)(
                slider, sliderArt[1], 2, sliderArt[2], -13, sliderArt[3], 2, sliderArt[0], 0);
    }
    videoValues(dialog);
    return 0;
}
OV_FAILURE(0)
METHOD MenuFinish(P owner, void *, int cancel);

METHOD VideoCommand(P dialog, void *, P sender, int event)
try
{
    auto &p = menu.draft;
    switch (at<int>(sender, 0x24))
    {
    case 2600:
        p.gamma = std::clamp(100 - at<int>(sender, 200), 0, 100);
        if (display)
            p.apply(display->gpu);
        break;
    case 2115:
        if (event == 700)
        {
            int index = game<gameAbi::Method<int>>(0x4e0769)(sender);
            if (index >= 0 && index < int(monitors.size()) && index != p.screen())
            {
                p.monitor = monitors[index].key;
                p.width = p.height = 0;
            }
        }
        break;
    case 2048:
        p.gamma = 50;
        p.monitor.clear();
        p.width = p.height = 0;
        videoValues(dialog);
        break;
    case IDOK:
    case IDCANCEL:
        MenuFinish(at<P>(dialog, 0x109), nullptr, at<int>(sender, 0x24) == IDCANCEL);
        game<gameAbi::Method<void, int>>(gameEntry::endDialog)(dialog, 0);
        break;
    case 9:
        at<gameAbi::Method<void>>(at<P>(dialog, 0), 0x14)(dialog);
        break;
    }
    return 0;
}
OV_FAILURE(0)
static void showAdvancedPage(P dialog);
METHOD BasicDefaults(P dialog);

METHOD BasicCommand(P dialog, void *, P sender, int event)
try
{
    int id = at<int>(sender, 0x24);
    auto &p = menu.draft;
    if (id == 2415 || id == 2416)
        p.classic = id == 2415;
    else if (id >= 2409 && id <= 2411)
        p.mode = 2411 - id;
    else if (id == 2900)
    {
        int sel = game<gameAbi::Method<int>>(0x4e0769)(sender);
        if (event == 700 && sel >= 0 && sel < int(p.panel().modes.size()))
        {
            p.width = sel ? p.panel().modes[sel].first : 0;
            p.height = sel ? p.panel().modes[sel].second : 0;
        }
    }
    else if (id == IDOK || id == IDCANCEL) {
        MenuFinish(at<P>(dialog, 0x109), nullptr, id == IDCANCEL);
        game<gameAbi::Method<void, int>>(gameEntry::endDialog)(dialog, 0);
    }
    else if (id == 9)
        at<gameAbi::Method<void>>(at<P>(dialog, 0), 0x14)(dialog);
    else if (id == 2048)
        BasicDefaults(dialog);
    else if (id == 2090 || id == 2091) {
        if (sender[0x84] <= 1) at<int>(config(), id == 2090 ? 0x169 : 0x16d) = sender[0x84];
    }
    else if (id >= 2400 && id <= 2402)
        at<int>(config(), 0x175) = id - 2400;
    else if (id == 2776)
        showAdvancedPage(dialog);
    return 0;
}
OV_FAILURE(0)
