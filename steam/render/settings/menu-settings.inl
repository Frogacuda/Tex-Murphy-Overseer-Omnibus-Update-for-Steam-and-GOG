struct Preference
{
    int control;
    const wchar_t *key;
    bool Presentation::*field;
};
constexpr Preference preferences[] = {
    {0, L"Surround", &Presentation::surround},
    {2771, L"Trilinear", &Presentation::trilinear}, {2772, L"MSAA", &Presentation::msaa},
    {2773, L"Anisotropy", &Presentation::aniso},
    {0, L"Bicubic", &Presentation::cubic},          {0, L"ExpandRange", &Presentation::expand},
    {0, L"Software", &Presentation::warp},          {0, L"Classic", &Presentation::classic}};
struct MenuSettings
{
    wchar_t file[MAX_PATH]{};
    Presentation saved, draft;
    std::string midi;
    std::vector<std::string> deviceNames;
    bool explicitCubic = false;
    int number(const wchar_t *key, int fallback) const
    {
        return *file ? int(GetPrivateProfileIntW(L"Presentation", key, fallback, file)) : fallback;
    }
    void load(Presentation fallback)
    {
        saved = fallback;
        for (auto &p : preferences)
        {
            auto v = number(p.key, 2);
            if (v == 0 || v == 1)
                saved.*p.field = v != 0;
        }
        if (!saved.trilinear)
            saved.aniso = false;
        explicitCubic = number(L"Bicubic", 2) != 2;
        saved.gamma = std::clamp(number(L"Gamma", 50), 0, 100);
        saved.mode = std::clamp(number(L"Mode", 2), 0, 2);
        saved.width = number(L"Width", 0);
        saved.height = number(L"Height", 0);
        wchar_t key[64]{};
        if (*file)
            GetPrivateProfileStringW(L"Presentation", L"Monitor", L"", key, 64, file);
        saved.monitor = key;
        if (!monitors.empty() && !saved.monitor.empty() && saved.monitor != saved.panel().key)
        {
            saved.mode = 2;
            saved.monitor.clear();
            saved.width = saved.height = 0;
        }
        draft = saved;
    }
    void start()
    {
        wcscpy_s(file, settings::path().c_str());
        refreshMonitors();
        require(!monitors.empty(), "display enumeration");
        load(Presentation{});
    }
    void finish(bool accept, Gpu &gpu)
    {
        if (accept)
        {
            auto write = [&](const wchar_t *key, std::wstring value) {
                if (!*file || !WritePrivateProfileStringW(L"Presentation", key, value.c_str(), file))
                    report("Cannot save presentation setting %ls", key);
            };
            for (auto &p : preferences)
                write(p.key, draft.*p.field ? L"1" : L"0");
            write(L"Gamma", std::to_wstring(draft.gamma));
            write(L"Mode", std::to_wstring(draft.mode));
            write(L"Width", std::to_wstring(draft.width));
            write(L"Height", std::to_wstring(draft.height));
            write(L"Monitor", draft.monitor);
            saved = draft;
        }
        saved.apply(gpu);
        draft = saved;
    }
};
MenuSettings menu;
