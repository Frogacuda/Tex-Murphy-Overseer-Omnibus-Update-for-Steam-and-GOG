// Toggle and edit the two layouts in the existing Keyboard dialog.
// The retail options controller owns a 20-byte draft across tab changes.
// Keep its profile storage dedicated to Classic, including saves on exit.
namespace controls
{
using Keys = std::array<unsigned char,20>;
constexpr Keys defaults{'W','S',VK_PRIOR,'X',VK_CONTROL,'Q','E','A','D',
                         VK_HOME,'R',VK_END,VK_SHIFT,'C',VK_CAPITAL,'Z','P',VK_SPACE};
constexpr size_t movementToggle = 17;
// The retail editor reserves a hidden caption row. Use it only in the
// Modern editor and preserve the underlying caption binding.
constexpr size_t toggleRow = 13;
Keys editorKeys(Keys keys)
{
    std::swap(keys[toggleRow], keys[movementToggle]);
    return keys;
}
struct Layout
{
    Keys keys = defaults;
    bool modern = false;
    int sensitivity = 100;
    bool invertY = false;
};
Layout read(const wchar_t *file)
{
    Layout result;
    if (!file || !*file) return result;
    result.modern = GetPrivateProfileIntW(L"Controls", L"Modern", 0, file) != 0;
    result.sensitivity = std::clamp(int(GetPrivateProfileIntW(L"Controls",L"MouseSensitivity",100,file)),1,400);
    result.invertY = GetPrivateProfileIntW(L"Controls",L"InvertY",0,file)!=0;
    Keys saved{};
    if (GetPrivateProfileStructW(L"Controls", L"ModernKeys", saved.data(), sizeof saved, file))
    {
        result.keys = saved;
        // Older layouts left the spare slot empty. Keep an explicit
        // assignment of Space to another action intact.
        if (!saved[movementToggle] && std::find(saved.begin(), saved.end(), VK_SPACE) == saved.end())
            result.keys[movementToggle] = VK_SPACE;
    }
    return result;
}
bool write(const Layout &layout, const wchar_t *file)
{
    Keys keys = layout.keys;
    return file && *file && WritePrivateProfileStructW(L"Controls",L"ModernKeys",keys.data(),sizeof keys,file)
        && WritePrivateProfileStringW(L"Controls",L"MouseSensitivity",std::to_wstring(layout.sensitivity).c_str(),file)
        && WritePrivateProfileStringW(L"Controls",L"InvertY",layout.invertY ? L"1" : L"0",file)
        && WritePrivateProfileStringW(L"Controls",L"Modern",layout.modern ? L"1" : L"0",file);
}
Layout &current()
{
    static Layout layout = read(settings::path().c_str());
    return layout;
}
struct Editor
{
    Layout draft;
    Keys classic{};
    void begin(P owner)
    {
        draft = current();
        memcpy(classic.data(),owner+0x4c,classic.size());
        if (draft.modern) memcpy(owner+0x4c,editorKeys(draft.keys).data(),draft.keys.size());
    }
    void exchange(P owner)
    {
        if (draft.modern)
        {
            memcpy(draft.keys.data(),owner+0x4c,draft.keys.size());
            draft.keys = editorKeys(draft.keys);
            memcpy(owner+0x4c,classic.data(),classic.size());
        }
        else
        {
            memcpy(classic.data(),owner+0x4c,classic.size());
            memcpy(owner+0x4c,editorKeys(draft.keys).data(),draft.keys.size());
        }
        draft.modern = !draft.modern;
    }
    void finish(P owner, bool cancel)
    {
        if (cancel) return;
        if (draft.modern)
        {
            memcpy(draft.keys.data(),owner+0x4c,draft.keys.size());
            draft.keys = editorKeys(draft.keys);
            memcpy(owner+0x4c,classic.data(),classic.size());
        }
        if (current().keys != draft.keys || current().modern != draft.modern)
        {
            current() = draft;
            if (!write(draft,settings::path().c_str())) report("Unable to save controls");
        }
    }
};
Editor editor;
void labels(P dialog)
{
    auto label = [&](int id, const char *text) {
        if (P c = item(dialog,id))
            at<void(__thiscall *)(P,const char *,int)>(at<P>(c,0),0xc8)(c,text,0);
    };
    label(2901, editor.draft.modern ? translation::ui("UI-Modern", "Modern", 24) : translation::ui("OV-1024-40", "Classic", 24));
    label(2902, editor.draft.modern ? translation::ui("UI-Crouch", "Crouch", 32) : translation::ui("OV-1024-12", "Down", 32));
}
}
METHOD KeysInit(P dialog)
try
{
    if (controls::editor.draft.modern)
        for (int id : {2903, 2090})
            if (P c = item(dialog, id))
            {
                game<gameAbi::Method<void>>(0x4c1020)(c); // MakeUnhidden
                game<gameAbi::Method<void>>(gameEntry::enableWindow)(c); // Enable
            }
    game<gameAbi::Method<void>>(0x45999b)(dialog);
    controls::labels(dialog);
    return 0;
}
OV_FAILURE(0)
METHOD KeysCommand(P dialog, void *, P sender, int event)
try
{
    int id=at<int>(sender,0x24);
    auto &editor=controls::editor;
    if (id==2901 || (id==2048 && editor.draft.modern))
    {
        P owner=at<P>(dialog,0x101);
        if (id==2901 && game<bool(__thiscall *)(P)>(0x459b49)(dialog)) return 0;

        if (id==2901) editor.exchange(owner);
        else memcpy(owner+0x4c,controls::editorKeys(controls::defaults).data(),controls::defaults.size());
        // Reopen this tab so transparent text gets a fresh background.
        at<int>(owner,0x24)=at<int>(owner,0x20);
        game<gameAbi::Method<void,int>>(gameEntry::endDialog)(dialog,0);
        return 0;
    }
    game<gameAbi::Method<void,P,int>>(0x459d51)(dialog,sender,event);
    return 0;
}
OV_FAILURE(0)
METHOD KeysHelp(P dialog)
try
{
    return menuHelp(dialog,translation::ui("UI-HelpControls", "Click Classic or Modern to switch layouts. Click a binding and press a key. "
        "Defaults resets this layout. In Modern, right-click or Movement Toggle switches mouse look. "
        "Arrow keys also move unless reassigned. Crouch toggles standing height.", 480));
}
OV_FAILURE(0)
