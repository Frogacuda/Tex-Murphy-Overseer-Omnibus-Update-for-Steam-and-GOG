@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~3"=="" exit /b 1
if /i "%~1"=="Release" goto config
if /i "%~1"=="Debug" goto config
echo Select Release or Debug.
exit /b 1
:config
cd /d "%~dp0.." || exit /b 1
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x86" (
    if not exist "%~2\VC\Auxiliary\Build\vcvars32.bat" (
        echo Use the Visual Studio x86 developer prompt or build Overseer.sln.
        exit /b 1
    )
    call "%~2\VC\Auxiliary\Build\vcvars32.bat" || exit /b 1
)
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x86" exit /b 1
set "dest=build\%~1"
for %%d in (build build\deps %dest% %dest%\shaders %dest%\candidate) do if not exist %%d mkdir %%d || exit /b 1
cd %dest% || exit /b 1
set "tools=..\..\tools"
set "r=..\..\steam\render"
set "native=%r%\native"
set "cfg=%~1"
cl /nologo /std:c++20 /utf-8 /MT /EHsc /bigobj /Od /FeOmniBuild.exe %tools%\OmniBuild.cpp || exit /b 1
call %tools%\Dependencies.cmd ..\deps || exit /b 1
for %%f in (conceal.inc row.inc port.h sse2.h threads.c) do copy /y "%native%\%%f" . >nul || exit /b 1
OmniBuild.exe prepare || exit /b 1

set "gameSymbols="
if /i "%cfg%"=="Debug" set "gameSymbols=/Z7"
cl /nologo /c /std:c++17 /O2 /Oi- /Ob1 /Gy /MT /arch:IA32 %gameSymbols% /Fomethods.obj ..\..\steam\methods.cpp || exit /b 1
OmniBuild.exe bindings || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHsc /Fegif-check.exe ..\..\steam\tests\gif-check.cpp || exit /b 1
gif-check.exe || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHsc /Fepuzzle-check.exe ..\..\steam\tests\puzzle-cue.cpp || exit /b 1
puzzle-check.exe || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHsc /Feview-check.exe ..\..\steam\tests\view-logic.cpp || exit /b 1
view-check.exe || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHsc /Femixer-check.exe ..\..\steam\tests\mixer-check.cpp ..\..\steam\audio\mixer.cpp || exit /b 1
mixer-check.exe || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHsc /Fepool-check.exe ..\..\steam\tests\segment-pool.cpp || exit /b 1
pool-check.exe || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHs /arch:IA32 /c ..\..\steam\tests\runtime-calls.cpp || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHs /arch:SSE2 /Oi- /Feservices-check.exe ..\..\steam\tests\runtime-services.cpp runtime-calls.obj || exit /b 1
services-check.exe || exit /b 1
for %%t in (animation sound) do (
    cl /nologo /std:c++17 /O2 /MT /EHsc /Fe%%t-check.exe ..\..\steam\tests\%%t\check.cpp || exit /b 1
    %%t-check.exe || exit /b 1
)
for %%s in (world overlay) do (
    fxc /nologo /O3 /T vs_4_0 /E %%s /Vn %%s /Fh shaders\%%s.h %r%\render.hlsl || exit /b 1
)
for %%s in (surface opaqueSurface layer ellipse dots film filmRange linearRange displayGamma) do (
    fxc /nologo /O3 /T ps_4_0 /E %%s /Vn %%s /Fh shaders\%%s.h %r%\render.hlsl || exit /b 1
)
call %native%\compile.cmd || exit /b 1
call %native%\kernels.cmd || exit /b 1
cl /nologo /O2 /MT /arch:SSE2 /std:c11 /FIport.h /FIstdio.h /I. /Iittiam\common /Iittiam\decoder /Iittiam\common\x86 /Iittiam\decoder\x86 /c recovered.c || exit /b 1
set "cpp=/O2 /DNDEBUG"
set "symbols="
if /i "%cfg%"=="Debug" (
    set "cpp=/Od /Ob0 /Z7"
    set "symbols=/debug:full /incremental:no /pdb:Overseer-Omnibus-Fix.pdb"
)
cl /nologo /std:c++17 /MT /EHsc /arch:SSE2 /I. /I%r% /Iittiam\common /Iittiam\decoder %cpp% /c %native%\play.cpp %r%\gpu.cpp %r%\game.cpp %r%\..\audio\adapter.cpp %r%\..\audio\output.cpp %r%\..\audio\mixer.cpp %r%\..\midi\music.cpp || exit /b 1
rem The VC4 vector iterators propagate exceptions after partial construction.
cl /nologo /std:c++17 /MT /EHs /arch:SSE2 /I. /I%r% %cpp% /c %r%\host.cpp || exit /b 1
link /nologo /Brepro /merge:.text=.runtime %symbols% @services.rsp reserve.obj methods.obj host.obj game.obj play.obj gpu.obj adapter.obj output.obj mixer.obj music.obj /out:host.exe /map:host.map /safeseh:no /manifest:no /subsystem:windows /opt:noref,noicf /base:0x400000 sse\select_sse.obj recovered.obj sse.lib dec.lib winmm.lib ole32.lib uuid.lib d3d11.lib dxgi.lib user32.lib gdi32.lib || exit /b 1
OmniBuild.exe link ..\.. || exit /b 1
copy /y Overseer-Omnibus-Fix.exe candidate\ >nul || exit /b 1
copy /y ittiam\LICENSE candidate\MPEG2-LICENSE.txt >nul || exit /b 1
copy /y ittiam\NOTICE candidate\MPEG2-NOTICE.txt >nul || exit /b 1
copy /y ac3\LICENSE candidate\AC3-LICENSE.txt >nul || exit /b 1
copy /y %native%\Changes.txt candidate\ >nul || exit /b 1
copy /y ..\..\distribution\Overseer-Readme.txt candidate\ >nul || exit /b 1
cd candidate || exit /b 1
(for %%f in (*.txt *.exe) do ..\OmniBuild.exe hash "%%f" || exit /b 1) >..\tested.sha256
if exist ..\..\..\play\DATA\ (
    copy /y Overseer-Omnibus-Fix.exe ..\..\..\play\Omnibus-%cfg%.exe >nul || exit /b 1
)
echo Completed %dest%\candidate
exit /b 0
