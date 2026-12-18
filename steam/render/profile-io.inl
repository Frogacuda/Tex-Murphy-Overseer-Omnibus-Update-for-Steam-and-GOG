static UINT ProfileNumber(LPCSTR section, LPCSTR key, INT fallback, LPCSTR file)
try
{
    if (!userProfile(file) || settings::path().empty())
        return GetPrivateProfileIntA(section, key, fallback, file);
    return GetPrivateProfileIntW(profileText(section).c_str(), profileText(key).c_str(), fallback,
                                 settings::path().c_str());
}
OV_FAILURE(fallback)

extern "C" DWORD __cdecl ProfileString(LPCSTR section, LPCSTR key, LPCSTR fallback, LPSTR out, DWORD size, LPCSTR file)
try
{
    if (!userProfile(file) || settings::path().empty())
        return GetPrivateProfileStringA(section, key, fallback, out, size, file);
    if (!out || !size)
        return 0;
    std::vector<wchar_t> value(size);
    DWORD n = GetPrivateProfileStringW(profileText(section).c_str(), profileText(key).c_str(),
                                       profileText(fallback).c_str(), value.data(), size, settings::path().c_str());
    int bytes = 0;
    while (n && !(bytes = WideCharToMultiByte(CP_ACP, 0, value.data(), n, out, size - 1, nullptr, nullptr)))
        --n;
    out[bytes] = 0;
    return bytes;
}
OV_FAILURE(0)

extern "C" BOOL __cdecl ProfileWrite(LPCSTR section, LPCSTR key, LPCSTR value, LPCSTR file)
try
{
    if (!userProfile(file))
        return WritePrivateProfileStringA(section, key, value, file);
    return !settings::path().empty() &&
           WritePrivateProfileStringW(section ? profileText(section).c_str() : nullptr,
                                      key ? profileText(key).c_str() : nullptr,
                                      value ? profileText(value).c_str() : nullptr, settings::path().c_str());
}
OV_FAILURE(0)


// GetPrivateProfileInt historically reports an explicit default as
// unchanged. The string-based option path distinguishes it from "*".
extern "C" unsigned char __cdecl ReadProfileNumber(LPCSTR section, LPCSTR key, int fallback,
                                                    int *value, LPCSTR file)
{
    *value = int(ProfileNumber(section, key, fallback, file));
    return *value != fallback;
}

extern "C" unsigned char __cdecl ReadProfileOption(LPCSTR section, LPCSTR key, int fallback,
                                                    int *value, LPCSTR file)
{
    char text[64] = "*";
    ProfileString(section, key, "*", text, sizeof(text), file);
    return profile_io::parse(text, fallback, *value);
}

extern "C" BOOL __cdecl WriteProfileNumber(LPCSTR section, LPCSTR key, int number, LPCSTR file)
{
    char text[16];
    std::snprintf(text, sizeof(text), "%d", number);
    return ProfileWrite(section, key, text, file);
}

extern "C" BOOL __cdecl WriteProfileHex(LPCSTR section, LPCSTR key, unsigned number, LPCSTR file)
{
    char text[16];
    std::snprintf(text, sizeof(text), "0x%x", number);
    return ProfileWrite(section, key, text, file);
}

extern "C" BOOL __cdecl FlushSettings(LPCSTR file)
{
    return ProfileWrite(nullptr, nullptr, nullptr, file);
}
