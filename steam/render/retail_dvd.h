#pragma once
#include <windows.h>
#include <string>
#include "../diagnostics.h"

namespace retailDVD
{
// Keep the disc mounted for the session. Both the movie decoder and
// the resource manager use absolute paths. Saves remain beside the EXE.
inline char data[9] = ".\\DATA\\";

inline bool contains(char letter, const char *relative)
{
    char file[MAX_PATH]{};
    sprintf_s(file, "%c:\\%s", letter, relative);
    DWORD a = GetFileAttributesA(file);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

inline char find()
{
    DWORD drives = GetLogicalDrives();
    for (int i = 0; i < 26; ++i)
    {
        if (!(drives & (1u << i))) continue;
        char root[] = "A:\\";
        root[0] += char(i);
        if (GetDriveTypeA(root) != DRIVE_CDROM) continue;
        char label[MAX_PATH]{};
        if (GetVolumeInformationA(root, label, MAX_PATH, nullptr, nullptr, nullptr, nullptr, 0) &&
            !_stricmp(label, "OVERSEER1") && contains(root[0], "OVERSEER\\CMAP.LS") &&
            contains(root[0], "DATA\\ACCELOGO.VOB") && contains(root[0], "DATA\\C01\\C01.000") &&
            contains(root[0], "DATA\\R01\\R01.000"))
            return root[0];
    }
    return 0;
}

inline bool locate()
{
    for (;;)
    {
        DWORD previous = 0;
        BOOL changed = SetThreadErrorMode(SEM_FAILCRITICALERRORS, &previous);
        const char drive = find();
        if (changed) SetThreadErrorMode(previous, nullptr);
        if (drive)
        {
            sprintf_s(data, "%c:\\DATA\\", drive);
            diagnostics::log("US retail DVD on %c:", drive);
            return true;
        }
        if (MessageBoxW(nullptr, L"Place the patch in your installed game folder or insert the US retail Overseer DVD or mount its disc image, "
                L"then select Retry. Leave the disc in the drive during play.",
                L"Overseer DVD", MB_RETRYCANCEL | MB_ICONINFORMATION | MB_SETFOREGROUND) != IDRETRY)
            return false;
    }
}

inline bool present(const wchar_t *file)
{
    DWORD attrs = GetFileAttributesW(file);
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

inline bool prepare(bool forceDisc)
{
    const bool local = !forceDisc && present(L"DATA\\ACCELOGO.VOB") &&
        present(L"DATA\\C01\\C01.000") && present(L"DATA\\R01\\R01.000");
    if (local && present(L"CMAP.LS") && present(L"RMAP.LS") && present(L"GRAPHICS.LS"))
    {
        diagnostics::log("Using installed media");
        return true;
    }
    if (!locate()) return false;
    // Copy only the small installed assets. Never run the original setup
    // or bring its system components into the modern installation.
    const wchar_t *files[] = {
        L"CHAR.LS", L"CMAP.LS", L"DEFAULT.INI", L"EXAM.DAT", L"FONTS.LS",
        L"GRAPHIC8.LS", L"GRAPHICS.LS", L"INV.LS", L"JIGSAW.LS", L"MCI.DAT",
        L"MUSIC.LS", L"MUSICTBL.LS", L"PUZZLE.LS", L"RMAP.LS", L"ROOM.LS",
        L"SENTRY.INI", L"SPECIAL.LS", L"STILLS.LS", L"TRAVEL.LS", L"TEXHELP.CMD"
    };
    for (auto name : files)
    {
        if (GetFileAttributesW(name) != INVALID_FILE_ATTRIBUTES) continue;
        std::wstring src = std::wstring(1, wchar_t(data[0])) + L":\\OVERSEER\\" + name;
        if (!CopyFileW(src.c_str(), name, TRUE))
        {
            diagnostics::log("DVD install failed for %ls (%lu)", name, GetLastError());
            MessageBoxW(nullptr, L"Could not copy the game files from the DVD. Check the disc "
                L"and extract the update to a writable folder.", L"Overseer DVD", MB_ICONERROR);
            return false;
        }
        SetFileAttributesW(name, FILE_ATTRIBUTE_NORMAL);
    }
    if (local) strcpy_s(data, ".\\DATA\\");
    if (CreateDirectoryW(L"players", nullptr)) return true;
    DWORD attrs = GetFileAttributesW(L"players");
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY)) return true;
    MessageBoxW(nullptr, L"Cannot create the players folder. Extract the DVD update to a writable folder.",
                L"Overseer DVD", MB_ICONERROR);
    return false;
}

} // namespace retailDVD
