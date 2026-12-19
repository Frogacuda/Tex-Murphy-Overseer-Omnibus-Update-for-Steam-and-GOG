// Scripts and travel icons use the five original volume bits. The installed
// edition serves every one from the same working directory.
namespace installedMedia
{
constexpr unsigned char mask = 0x1f;
constexpr char data[] = ".\\DATA\\";
}

extern "C" void __cdecl LocalVolumes() noexcept
{
    *game<P>(0x564cd8) = installedMedia::mask;
}

extern "C" int __fastcall LocalDataPath(char *path, void *, int) noexcept
{
    if (!path) return 0;
    memcpy(path, installedMedia::data, sizeof installedMedia::data);
    return 1;
}

extern "C" int __cdecl LocalExaminationPath(int item, int, char *path) noexcept
{
    if (!path) return 0;
    // Both callers provide at least 32 bytes, including the terminator.
    return std::snprintf(path, 32, "%sEXAM\\EXAM.%03d", installedMedia::data, item) > 0;
}
