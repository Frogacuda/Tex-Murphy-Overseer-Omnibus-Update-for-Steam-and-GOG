namespace slotFiles {
using views::invoke;

static bool validName(const char *name)
{
    return name && *name && !strpbrk(name, "\\/:*?\"<>|") && strcmp(name, ".") && strcmp(name, "..");
}

// The file manager resolves archive opens against the current game directory.
class Directory {
    bool entered;
public:
    explicit Directory(int path) : entered(game<int(__cdecl *)(P)>(0x51a5f0)(game<P>(path)) == 0) {}
    ~Directory() { if (entered) game<int(__cdecl *)(P)>(0x51a5f0)(game<P>(0x54077c)); }
    explicit operator bool() const { return entered; }
};

extern "C" void __fastcall RemovePlayerFiles(P, void *, const char *player)
{
    if (!validName(player) || strlen(player) > 64) return;
    char filename[80]{};
    if (Directory players{0x53e978}) {
        sprintf_s(filename, "%s.plr", player);
        DeleteFileA(filename);
    }
    Directory games(0x53e86c);
    if (!games) return;
    sprintf_s(filename, "%s.*", player);
    WIN32_FIND_DATAA file{};
    HANDLE search = FindFirstFileA(filename, &file);
    if (search == INVALID_HANDLE_VALUE) return;
    size_t n = strlen(player);
    do {
        // Ignore short-name matches and other profiles with a common prefix.
        const char *name = file.cFileName;
        if (!(file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
            !_strnicmp(name, player, n) && name[n] == '.' && !strchr(name+n+1, '.'))
            DeleteFileA(name);
    } while (FindNextFileA(search, &file));
    FindClose(search);
}

// Keep the 256-byte directory entry separate from the 7936-byte game state.
// The date uses tm_year and tm_mon (years since 1900 and zero-based months).
static void makeHeader(P header, P state, const char *player, unsigned char mode,
    const char *description, const SYSTEMTIME &now)
{
    memset(header, 0, 256);
    header[0] = 1;
    memcpy(header+1, player, std::min<size_t>(strlen(player), 63));
    header[0x41] = state[0x1c9];
    at<short>(header, 0x42) = static_cast<short>(now.wYear-1900);
    header[0x44] = static_cast<unsigned char>(now.wMonth-1);
    header[0x45] = static_cast<unsigned char>(now.wDay);
    header[0x46] = static_cast<unsigned char>(now.wHour);
    header[0x47] = static_cast<unsigned char>(now.wMinute);
    header[0x48] = static_cast<unsigned char>(now.wSecond);
    if (description) memcpy(header+0x49, description, strnlen(description, 143));
    at<short>(header, 0xd9) = at<short>(state, 0x100);
    at<short>(header, 0xdb) = at<short>(state, 0x103);
    header[0xdd] = state[0x105];
    header[0xde] = mode;
    at<short>(header, 0xdf) = at<short>(state, 0x10d);
}

extern "C" int __fastcall WriteSaveSlot(P state, void *, char *filename, char *description)
{
    if (!validName(filename)) return -1;
    SYSTEMTIME now{};
    GetLocalTime(&now);
    unsigned char header[256];
    makeHeader(header, state, game<char *>(0x567631), *game<P>(0x567691), description, now);
    Directory games(0x53e86c);
    if (!games) return -1;
    P files = gameAbi::slot(gameSlot::packReader);
    P file = invoke<P>(gameEntry::openGameArchive, files, filename, 32);
    if (!file) return -1;
    invoke(0x49f2c9, files, file, header, 256);
    invoke(0x49f2c9, files, file, state+256, 0x1f00);
    invoke(gameEntry::closeStream, files, file);
    return 0;
}

extern "C" int __fastcall ConfirmSaveSlot(P self, void *)
{
    char slot[5]{}, filename[80]{};
    invoke(0x4cf9c1, helpEvents::child(self, 0x7e7), slot, 4);
    const char *player = game<char *>(0x567631);
    if (!validName(player) || strlen(player) > 64) return -1;
    sprintf_s(filename, "%s.%03d", player, atoi(slot));
    {
        Directory games(0x53e86c);
        if (!games) return -1;
        if (GetFileAttributesA(filename) != INVALID_FILE_ATTRIBUTES) {
            char format[101]{}, caption[101]{}, message[256]{};
            P resources = gameAbi::slot(gameSlot::resources);
            invoke(gameEntry::getString, resources, 20, format, 100);
            _snprintf_s(message, _TRUNCATE, format, filename);
            invoke(gameEntry::getString, resources, 15, caption, 100);
            if (invoke<int>(gameEntry::windowMessageDialog, at<P>(puzzle::manager(), 4), message, caption, 4) != IDYES)
                return -1;
        }
    }
    char description[145]{};
    invoke(0x4cf9c1, helpEvents::child(self, 0x7d7), description, 144);
    description[143] = 0;
    WriteScene(game<P>(gameSlot::profile), nullptr, filename, description);
    return 0;
}
}
