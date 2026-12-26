#include "../render/gpu.h"
#include "../settings.h"
#include <cassert>
#include <cstdio>
#include <functional>

namespace {
using namespace native;
void report(const char *, const wchar_t *) { assert(false && "settings write failed"); }
#include "../render/settings/monitor-modes.inl"
#include "../render/settings/menu-settings.inl"
}

int main()
{
    // Never call start() here. All profile reads and writes stay in a fresh directory.
    wchar_t temp[MAX_PATH], dir[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,temp) && GetTempFileNameW(temp,L"ovr",0,dir));
    assert(DeleteFileW(dir) && CreateDirectoryW(dir,nullptr));
    auto legacy=std::wstring(dir)+L"\\Tex.ini";
    auto write=[](const wchar_t *path,const wchar_t *key,const wchar_t *value) {
        assert(WritePrivateProfileStringW(L"Presentation",key,value,path));
    };
    write(legacy.c_str(),L"Gamma",L"73");
    assert(WritePrivateProfileStringW(L"Controls",L"Modern",L"1",legacy.c_str()));
    auto file=settings::prepare(dir,dir);
    assert(!file.empty());
    wcscpy_s(menu.file,file.c_str());
    monitors.push_back({L"primary","primary",{},{},{{1920,1080},{800,600}}});
    menu.load();
    assert(menu.saved.gamma==73 && menu.saved.mode==2 && !menu.saved.classic);
    assert(menu.saved.msaa && menu.saved.trilinear && menu.saved.aniso && !menu.saved.warp);
    assert(!menu.saved.surround && menu.saved.cubic && !menu.explicitCubic);
    Gpu gpu{};
    menu.draft.gamma=35;
    menu.draft.apply(gpu);
    assert(gpu.gammaPower>1);
    menu.finish(false,gpu);
    assert(menu.draft.gamma==73 && gpu.gammaPower<1 && menu.number(L"Gamma",0)==73);
    menu.draft.gamma=64;
    menu.draft.warp=true;
    menu.draft.surround=true;
    menu.draft.width=800;
    menu.draft.height=600;
    gpu.software=true;
    menu.finish(true,gpu);
    assert(!gpu.anisotropic && menu.saved.aniso && menu.explicitCubic);
    assert(!menu.saved.useMSAA() && !menu.saved.useAnisotropy());
    assert(settings::prepare(dir,dir)==file);
    menu.load();
    assert(menu.saved.gamma==64 && menu.saved.warp && menu.saved.surround && menu.saved.resolution()==1);
    assert(menu.saved.msaa && menu.saved.aniso && menu.explicitCubic);
    assert(GetPrivateProfileIntW(L"Controls",L"Modern",0,file.c_str())==1);
    assert(GetPrivateProfileIntW(L"Presentation",L"Gamma",0,legacy.c_str())==73);
    write(menu.file,L"Monitor",L"disconnected");
    write(menu.file,L"Mode",L"1");
    write(menu.file,L"Gamma",L"140");
    write(menu.file,L"Trilinear",L"0");
    menu.load();
    assert(menu.saved.monitor.empty() && menu.saved.mode==2 && !menu.saved.width && !menu.saved.height);
    assert(menu.saved.gamma==100 && !menu.saved.trilinear && !menu.saved.aniso);
    auto p=menu.saved;
    p.warp=false;
    p.setAnisotropy(true);
    assert(p.trilinear && p.useAnisotropy());
    p.setTrilinear(false);
    assert(!p.aniso && !p.useAnisotropy());
    p.setTrilinear(true);
    assert(!p.aniso);
    p.setGamma(-1);
    assert(p.gamma==0);
    p.classic=true;
    p.mode=0;
    p.selectMonitor(L"primary");
    p.width=800; p.height=600;
    p.resetBasic();
    assert(p.mode==2 && !p.classic && !p.width && !p.height && p.monitor==L"primary");
    assert(p.surround && p.gamma==0 && !p.aniso);
    p.resetAdvanced();
    assert(p.useAnisotropy() && p.useMSAA() && !p.surround && p.gamma==0);
    auto other=p;
    other.msaa=false;
    assert(other.resetNeeded(p));
    other.warp=p.warp=true;
    assert(!other.resetNeeded(p));
    p.warp=false;
    assert(other.resetNeeded(p));
    p.apply(gpu);
    assert(!gpu.anisotropic);
    gpu.software=false;
    p.apply(gpu);
    assert(gpu.anisotropic);
    assert(DeleteFileW(file.c_str()) && DeleteFileW(legacy.c_str()));
    assert(RemoveDirectoryW((std::wstring(dir)+L"\\Overseer").c_str()) && RemoveDirectoryW(dir));
    puts("Presentation settings, legacy import, cancel and persistence passed.");
}
