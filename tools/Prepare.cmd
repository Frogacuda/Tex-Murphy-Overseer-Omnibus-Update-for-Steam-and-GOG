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

OmniBuild.exe tables ..\..\steam\data || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHsc /Fesettings-check.exe ..\..\steam\tests\settings-check.cpp user32.lib || exit /b 1
settings-check.exe || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHsc /Fegif-check.exe ..\..\steam\tests\gif-check.cpp || exit /b 1
gif-check.exe || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHsc /Fepuzzle-check.exe ..\..\steam\tests\puzzle-cue.cpp || exit /b 1
puzzle-check.exe || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHsc /Feview-check.exe ..\..\steam\tests\view-logic.cpp || exit /b 1
view-check.exe || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHsc /Fetranslation-check.exe ..\..\steam\tests\translation-check.cpp || exit /b 1
translation-check.exe || exit /b 1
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
exit /b 0
