METHOD LoadOptions(P settings, void *, int defaults)
try
{
    game<gameAbi::Method<void, int>>(0x46985b)(settings, defaults);
    at<int>(settings, 0x1cc) = 0; // Local DVD assets regardless of legacy VIDTYPE.
    at<int>(settings, 0x191) = 3;
    at<int>(settings, 0x195) = 1;
    at<int>(settings, 0x199) = 100;
    at<int>(settings, 0x1a1) = 1;
    at<int>(settings, 0x17d) = 0;
    at<int>(settings, 0x171) = 0;
    return 0;
}
OV_FAILURE(0)
METHOD AudioInit(P dialog)
try
{
    game<gameAbi::Method<void>>(0x499407)(dialog);
    audioValues(dialog);
    return 0;
}
OV_FAILURE(0)
METHOD AudioCommand(P dialog, void *, P sender, int event)
try
{
    auto id = at<int>(sender, 0x24);
    game<gameAbi::Method<void, P, int>>(0x499d51)(dialog, sender, event);
    if (id == 2502 && event == 500)
    {
        int row = game<gameAbi::Method<int>>(gameEntry::currentSelection)(sender);
        if (row >= 0 && size_t(row) < menu.deviceNames.size())
        {
            menu.midi = menu.deviceNames[row];
            strcpy_s(reinterpret_cast<char *>(config() + 0x89), 80, menu.midi.c_str());
        }
    }
    if (id == 2048)
    {
        menu.midi.clear();
        at<int>(at<P>(dialog, 0x10d), 0x70) = 1;
        audioValues(dialog);
    }
    return 0;
}
OV_FAILURE(0)
