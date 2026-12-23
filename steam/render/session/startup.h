#pragma once
#include <windows.h>
#include "../../translation.h"
#include <cwchar>
#include <string>

namespace startup
{
// A launcher can pass a list of layers to its child process. Match only
// complete layer names. A setting on another executable is irrelevant.
inline bool legacyWindows(const OSVERSIONINFOA &os, const wchar_t *layers)
{
    if (os.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS && os.dwMajorVersion == 4)
        return true;
    while (layers && *layers)
    {
        layers += std::wcsspn(layers, L" \t\r\n");
        auto length = std::wcscspn(layers, L" \t\r\n");
        if (length == 5 && (!_wcsnicmp(layers, L"WIN95", length) || !_wcsnicmp(layers, L"WIN98", length)))
            return true;
        layers += length;
    }
    return false;
}

inline bool confirm(const OSVERSIONINFOA &os, const wchar_t *layers)
{
    if (!legacyWindows(os, layers))
        return true;

    constexpr auto message =
        L"Windows 95/98 compatibility mode can cause crashes or interfere with video and sound.\n\n"
        L"Choose No to exit. In the game folder, right-click the executable you launched and select "
        L"Properties > Compatibility. Clear \"Run this program in compatibility mode for\" and select Apply. "
        L"If the option is locked, check \"Change settings for all users\".\n\n"
        L"If Steam or GOG restores the setting, try launching the Omnibus Fix executable directly "
        L"from the game folder.\n\nContinue anyway?";
    wchar_t body[1801]{}, title[128]{};
    const char *warning=translation::compatibilityWarning();
    bool localized=warning && MultiByteToWideChar(1252,0,warning,-1,body,_countof(body));
    MultiByteToWideChar(1252,0,translation::ui("OV-startup-37-0",
        "Tex Murphy: Overseer - Compatibility mode",127),-1,title,_countof(title));
    return MessageBoxW(nullptr, localized ? body : message, title,
                       MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2 | MB_SETFOREGROUND) == IDYES;
}

inline bool writableSaves(const std::wstring &base)
{
    std::wstring dir = base + L"games";
    if (!CreateDirectoryW(dir.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
    std::wstring probe = dir + L"\\.omnibus-" + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    HANDLE h = CreateFileW(probe.c_str(),GENERIC_WRITE|DELETE,0,nullptr,CREATE_NEW,
                           FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,nullptr);
    if (h==INVALID_HANDLE_VALUE) return false;
    CloseHandle(h);
    return true;
}

inline bool checkCompatibility()
{
    // We want the version Windows presents to this game, including version
    // emulation. A host OS feature test would answer a different question.
    OSVERSIONINFOA os{};
    os.dwOSVersionInfoSize = sizeof(os);
#pragma warning(push)
#pragma warning(disable : 4996)
    GetVersionExA(&os);
#pragma warning(pop)
    wchar_t layers[1024]{};
    if (GetEnvironmentVariableW(L"__COMPAT_LAYER", layers, 1024) >= 1024)
        layers[0] = 0;
    return confirm(os, layers);
}
} // namespace startup
