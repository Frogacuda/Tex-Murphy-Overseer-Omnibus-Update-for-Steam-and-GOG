#pragma once
#include <windows.h>
#include <cstdio>
#include <cstdarg>

namespace diagnostics
{
// Enabled by the game host only. Do not collect command lines, save names
// or user paths. Limit retained output to two 128 KiB files.
inline wchar_t file[MAX_PATH]{}, previous[MAX_PATH]{};
inline SRWLOCK lock = SRWLOCK_INIT;
inline void log(const char *fmt, ...)
{
    if (!file[0] || !TryAcquireSRWLockExclusive(&lock)) return;
    char line[512]{};
    va_list args;
    va_start(args,fmt);
    _vsnprintf_s(line,sizeof line,_TRUNCATE,fmt,args);
    va_end(args);
    WIN32_FILE_ATTRIBUTE_DATA info{};
    bool ready = true;
    if (GetFileAttributesExW(file,GetFileExInfoStandard,&info) &&
        (info.nFileSizeHigh || info.nFileSizeLow >= 128*1024))
        ready = MoveFileExW(file,previous,MOVEFILE_REPLACE_EXISTING) != FALSE;
    FILE *out = nullptr;
    if (ready && !_wfopen_s(&out,file,L"a"))
    {
        fprintf(out,"%llu %s\n",GetTickCount64(),line);
        fclose(out);
    }
    ReleaseSRWLockExclusive(&lock);
}
}

// A C++ exception cannot unwind through the original x86 client. Keep
// each exported function's calling convention and failure result explicit.
#define OV_FAILURE(value) catch (...) { diagnostics::log("Exception in %s",__FUNCTION__); return (value); }
#define OV_FAILURE_VOID catch (...) { diagnostics::log("Exception in %s",__FUNCTION__); return; }
