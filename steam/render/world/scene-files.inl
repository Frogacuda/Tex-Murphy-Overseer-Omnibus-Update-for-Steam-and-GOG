namespace sceneFiles
{
static P reader() { return gameAbi::slot(gameSlot::packReader); }
static P open(const char *path) { return views::invoke<P>(gameEntry::openGameArchive, reader(), path, 0); }

// The game checks for an override beside the executable before trying
// the installed folder. A number of -1 asks for the folder itself.
extern "C" P __fastcall OpenLooseResource(char *path, void *, unsigned folder, int number)
{
    if (folder > 97) return nullptr;
    const char *stem = game<const char *>(0x53dab0) + 31 * folder;
    if (number == -1) {
        std::snprintf(path, 31, "%.30s", stem);
        return nullptr;
    }
    std::snprintf(path, 80, "%.30s.%03d", stem, number);
    return open(path);
}

static void installed(char *path, unsigned folder, int number)
{
    LocalDataPath(path, nullptr, folder);
    views::invoke(0x45bccb, reinterpret_cast<P>(path), folder, number);
}

extern "C" P __cdecl OpenSceneResource(unsigned source, int number)
{
    char path[96]{};
    const char *name = path;
    P file;
    if (source > 97) {
        name = reinterpret_cast<const char *>(source);
        file = open(name);
    } else {
        file = OpenLooseResource(path, nullptr, source, number);
        if (!file) {
            installed(path, source, number);
            file = open(path);
        }
    }
    if (!file) ReportFileError(0, name);
    return file;
}

extern "C" int __cdecl LocateSceneResource(unsigned folder, int number, char *out, unsigned char installedOnly)
{
    if (!out) return 0;
    *out = 0;
    if (folder > 97) return 0;
    char path[96]{};
    P probe = installedOnly ? nullptr : OpenLooseResource(path, nullptr, folder, number);
    if (probe) views::invoke(gameEntry::closeStream, reader(), probe);
    else installed(path, folder, number);
    memcpy(out, path, strlen(path) + 1);
    return 1;
}

extern "C" void __fastcall ValidateDriveChoices(P settings, void *)
{
    // Imported profiles retain the original drive list and eight selectors.
    P letters = settings + 0x1a5;
    size_t size = strnlen(reinterpret_cast<char *>(letters), 0x1b);
    int count = at<int>(settings, 0x1c8);
    for (int i = 0; i < count && i < 8; ++i) {
        auto &choice = settings[0x1c0 + i];
        if (choice && !memchr(letters, choice, size)) choice = letters[0];
    }
}
}

extern "C" P __fastcall InitSettingsRecord(P settings, void *, const char *name)
{
    memset(settings + 0x1fc, 0, 16);
    std::snprintf(reinterpret_cast<char *>(settings), 0xda, "%s", name);
    settings[0xd9] = settings[0x1d8] = 0;
    memset(settings + 0x1a5, 0, 0x1cc - 0x1a5);
    return settings;
}
