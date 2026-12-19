// The original client builds ANSI filenames in fixed buffers. Redirect only
// its writable profiles at the API boundary, leaving Default.ini untouched.
static bool userProfile(LPCSTR file)
{
    if (!file)
        return false;
    const char *name = file;
    for (; *file; ++file)
        if (*file == '\\' || *file == '/')
            name = file + 1;
    return !_stricmp(name, "Tex.ini") || !_stricmp(name, "Sentry.ini");
}

static std::wstring profileText(LPCSTR text)
{
    if (!text)
        return {};
    int n = MultiByteToWideChar(CP_ACP, 0, text, -1, nullptr, 0);
    std::wstring value(n, 0);
    if (n)
        MultiByteToWideChar(CP_ACP, 0, text, -1, value.data(), n);
    return value;
}

extern "C" HFILE WINAPI SettingsExist(LPCSTR original, LPOFSTRUCT info, UINT flags)
try
{
    const auto &file = settings::path();
    if (file.empty())
        return OpenFile(original, info, flags);
    // A new profile may contain only Sentry and presentation settings.
    wchar_t section[8]{};
    return GetPrivateProfileSectionW(L"SYSTEM", section, 8, file.c_str()) ? 1 : HFILE_ERROR;
}
OV_FAILURE(HFILE_ERROR)
