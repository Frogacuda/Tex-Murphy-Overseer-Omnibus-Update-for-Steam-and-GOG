// The host owns the process runtime and invokes the game initializers.
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include "session/startup.h"
#include "../diagnostics.h"
#include <dbghelp.h>
#include <string>

// Keep the compiler helpers available even when optimization removes all
// native calls. The game enters them through fixed-address tail jumps.
#define CRT_ENTRY(name, va, symbol) __pragma(comment(linker, "/include:" #symbol))
#include "../game/runtime-entries.inc"
#undef CRT_ENTRY

#include "../game/runtime-services.h"
#include <float.h>
#define STATIC_SERVICE(va, symbol) __pragma(comment(linker, "/include:" #symbol))
#define GAME_SERVICE(va, name)
#include "../game/runtime-services.inc"
#undef GAME_SERVICE
#undef STATIC_SERVICE

namespace
{
wchar_t dumpFile[MAX_PATH]{};
decltype(&MiniDumpWriteDump) writeDump = nullptr;
LONG WINAPI onCrash(EXCEPTION_POINTERS *error)
{
    HANDLE file = CreateFileW(dumpFile,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (file != INVALID_HANDLE_VALUE)
    {
        MINIDUMP_EXCEPTION_INFORMATION info{GetCurrentThreadId(),error,FALSE};
        writeDump(GetCurrentProcess(),GetCurrentProcessId(),file,MiniDumpNormal,&info,nullptr,nullptr);
        CloseHandle(file);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
void beginDiagnostics()
{
    wchar_t folder[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA",folder,MAX_PATH);
    if (!n || n >= MAX_PATH-40) return;
    wcscat_s(folder,L"\\Overseer");
    if (!CreateDirectoryW(folder,nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return;
    swprintf_s(diagnostics::file,L"%ls\\Omnibus.log",folder);
    swprintf_s(diagnostics::previous,L"%ls\\Omnibus.previous.log",folder);
    diagnostics::log("Overseer Omnibus 1.2.0");
    // Dumps may contain private process memory. Require an explicit opt-in.
    wchar_t flag[2]{}, library[MAX_PATH]{};
    if (GetEnvironmentVariableW(L"OVERSEER_CRASH_DUMP",flag,2)!=1 || flag[0]!=L'1') return;
    n = GetSystemDirectoryW(library,MAX_PATH);
    if (!n || n>=MAX_PATH-13) return;
    wcscat_s(library,L"\\dbghelp.dll");
    auto module = LoadLibraryW(library);
    if (!module) return;
    writeDump = reinterpret_cast<decltype(writeDump)>(GetProcAddress(module,"MiniDumpWriteDump"));
    swprintf_s(dumpFile,L"%ls\\Omnibus.dmp",folder);
    if (writeDump) SetUnhandledExceptionFilter(onCrash);
}
bool prepareInstallation()
{
    wchar_t path[MAX_PATH]{};
    DWORD n = GetModuleFileNameW(nullptr,path,MAX_PATH);
    if (!n || n>=MAX_PATH) return MessageBoxW(nullptr,L"Cannot check the save folder for this installation path. Continue anyway?",
            L"Overseer",MB_YESNO|MB_ICONWARNING)==IDYES;
    auto slash = wcsrchr(path,L'\\');
    if (!slash) return false;
    slash[1] = 0;
    // Scripts and archive paths use .\DATA even when a launcher supplies
    // a different working directory. Set the root before entering the game.
    if (!SetCurrentDirectoryW(path))
    {
        diagnostics::log("Cannot select install directory (%lu)", GetLastError());
        MessageBoxW(nullptr, L"Unable to open the folder containing Overseer.", L"Overseer", MB_ICONERROR);
        return false;
    }
    DWORD attrs = GetFileAttributesW(L"DATA");
    if (attrs == INVALID_FILE_ATTRIBUTES || !(attrs & FILE_ATTRIBUTE_DIRECTORY))
    {
        diagnostics::log("Missing local DATA directory");
        MessageBoxW(nullptr, L"Overseer could not find its DATA folder. Place the Omnibus executable "
                              L"beside the DATA folder in the installed game directory.",
                    L"Overseer - Missing game data", MB_ICONERROR);
        return false;
    }
    if (startup::writableSaves(path)) return true;
    diagnostics::log("Save directory unavailable");
    return MessageBoxW(nullptr,L"Overseer cannot write to the games folder. Progress may be lost. "
        L"Move the installation to a writable folder or allow your account to write saves.\n\nContinue anyway?",
        L"Overseer - Save folder",MB_ICONWARNING|MB_YESNO|MB_DEFBUTTON2)==IDYES;
}
}
extern "C" int StartGame(HINSTANCE, const char *, int);

int WINAPI WinMain(_In_ HINSTANCE module, _In_opt_ HINSTANCE, _In_ LPSTR arguments, _In_ int show)
{
    try
    {
        beginDiagnostics();
        if (!startup::checkCompatibility() || !prepareInstallation()) return 0;
    }
    catch (...)
    {
        MessageBoxW(nullptr,L"Unable to initialize startup settings.",L"Overseer",MB_ICONERROR);
        return 1;
    }
    auto* image = reinterpret_cast<unsigned char*>(module);
    // VC4 selected double precision before running global constructors.
    _controlfp(_PC_53, _MCW_PC);
    using Initializer = void (__cdecl *)();
    auto* first = reinterpret_cast<Initializer*>(image + 0x139008);
    for (unsigned i = 0; i < 22; ++i) first[i]();
    return StartGame(module, arguments, show);
}
