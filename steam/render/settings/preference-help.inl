static int menuHelp(P dialog, const char *text)
{
    game<int(__thiscall *)(P, const char *, const char *, unsigned)>(gameEntry::windowMessageDialog)(dialog, text, "Preferences", 2);
    return 0;
}
METHOD AdvancedHelp(P dialog)
try
{
    return menuHelp(dialog, "Antialias and Anisotropy require hardware rendering. Turn Trilinear off "
                            "for nearest-neighbor textures. 5.1 falls back to stereo on stereo devices.");
}
OV_FAILURE(0)
METHOD MoviesHelp(P dialog)
try
{
    return menuHelp(dialog, "Brightness adjusts the entire game. The midpoint is neutral. OK saves your changes and "
                            "Cancel restores them. Changing monitors resets resolution to native.");
}
OV_FAILURE(0)
METHOD BasicHelp(P dialog)
try
{
    return menuHelp(dialog, "Aspect ratio applies on restart. Borderless uses the desktop and scales the selected "
                            "resolution to fit. Movies always fit the display.");
}
OV_FAILURE(0)
METHOD AudioHelp(P dialog)
try
{
    return menuHelp(dialog, outputs::hasRecordings()
        ? "Mute both silences effects, voices and movies. Select HQ Remastered or a Windows MIDI output for music."
        : "Mute both silences effects, voices and movies. Select a Windows MIDI output for music. If none is available, music stays silent.");
}
OV_FAILURE(0)
