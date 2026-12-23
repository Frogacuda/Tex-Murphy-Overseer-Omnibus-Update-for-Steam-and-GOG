static int menuHelp(P dialog, const char *text)
{
    game<int(__thiscall *)(P, const char *, const char *, unsigned)>(gameEntry::windowMessageDialog)(dialog, text, translation::ui("UI-Preferences", "Preferences", 48), 2);
    return 0;
}
METHOD AdvancedHelp(P dialog)
try
{
    return menuHelp(dialog, translation::ui("UI-HelpAdvanced", "Antialias and Anisotropy require hardware rendering. Turn Trilinear off "
                            "for nearest-neighbor textures. 5.1 falls back to stereo on stereo devices.", 480));
}
OV_FAILURE(0)
METHOD MoviesHelp(P dialog)
try
{
    return menuHelp(dialog, translation::ui("UI-HelpVideo", "Brightness adjusts the entire game. The midpoint is neutral. OK saves your changes and "
                            "Cancel restores them. Changing monitors resets resolution to native.", 480));
}
OV_FAILURE(0)
METHOD BasicHelp(P dialog)
try
{
    return menuHelp(dialog, translation::ui("UI-HelpBasic", "Aspect ratio applies on restart. Borderless uses the desktop and scales the selected "
                            "resolution to fit. Movies always fit the display.", 480));
}
OV_FAILURE(0)
METHOD AudioHelp(P dialog)
try
{
    return menuHelp(dialog, outputs::hasRecordings()
        ? translation::ui("UI-HelpAudioHQ", "Mute both silences effects, voices and movies. Select HQ Remastered or a Windows MIDI output for music.", 480)
        : translation::ui("UI-HelpAudio", "Mute both silences effects, voices and movies. Select a Windows MIDI output for music. If none is available, music stays silent.", 480));
}
OV_FAILURE(0)
