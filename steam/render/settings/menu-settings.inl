struct Preference
{
    const wchar_t *key;
    bool Presentation::*field;
};
constexpr Preference preferences[] = {
    {L"Surround", &Presentation::surround},
    {L"Trilinear", &Presentation::trilinear},
    {L"MSAA", &Presentation::msaa},
    {L"Anisotropy", &Presentation::aniso},
    {L"Bicubic", &Presentation::cubic},
    {L"ExpandRange", &Presentation::expand},
    {L"Software", &Presentation::warp},
    {L"Classic", &Presentation::classic}};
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
    void load()
    {
        saved = Presentation{};
        explicitCubic = false;
        for (const auto &p : preferences)
        {
            int v = number(p.key, 2);
            if (v != 0 && v != 1) continue;
            saved.*p.field = v != 0;
            if (p.field == &Presentation::cubic) explicitCubic = true;
        }
        // A saved nearest-neighbor choice wins over a stale anisotropy bit.
        saved.setTrilinear(saved.trilinear);
        saved.setGamma(number(L"Gamma", saved.gamma));
        saved.mode = std::clamp<int>(number(L"Mode", saved.mode), Presentation::windowed, Presentation::borderless);
        saved.width = number(L"Width", 0);
        saved.height = number(L"Height", 0);
        wchar_t key[64]{};
        if (*file)
            GetPrivateProfileStringW(L"Presentation", L"Monitor", L"", key, 64, file);
        saved.monitor = key;
        if (!monitors.empty() && !saved.monitor.empty() && saved.monitor != saved.panel().key)
        {
            saved.mode = Presentation::borderless;
            saved.selectMonitor({});
        }
        draft = saved;
    }
    void start()
    {
        wcscpy_s(file, settings::path().c_str());
        refreshMonitors();
        require(!monitors.empty(), "display enumeration");
        load();
    }
    void finish(bool accept, Gpu &gpu)
    {
        if (accept)
        {
            auto write = [&](const wchar_t *key, std::wstring value) {
                if (*file && WritePrivateProfileStringW(L"Presentation", key, value.c_str(), file))
                    return true;
                report("Cannot save presentation setting %ls", key);
                return false;
            };
            for (const auto &p : preferences)
                if (write(p.key, draft.*p.field ? L"1" : L"0") && p.field == &Presentation::cubic)
                    explicitCubic = true;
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
