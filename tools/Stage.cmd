@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0.." || exit /b 1
set "dest=build\%~1"
cd "%dest%" || exit /b 1
set "native=..\..\steam\render\native"
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x86" (
    call "%~2\VC\Auxiliary\Build\vcvars32.bat" || exit /b 1
)
cl /nologo /std:c++17 /O2 /MT /EHsc /Fescript-check.exe ..\..\steam\tests\script-check.cpp ^
    objects\methods.obj objects\host.obj objects\game.obj objects\gpu.obj objects\play.obj ^
    objects\adapter.obj objects\output.obj objects\mixer.obj objects\music.obj ^
    tables.obj sse\select_sse.obj recovered.obj sse.lib dec.lib winmm.lib ole32.lib uuid.lib ^
    d3d11.lib dxgi.lib user32.lib gdi32.lib /link /subsystem:console /opt:noicf || exit /b 1
script-check.exe || exit /b 1
OmniBuild.exe audit Overseer-Omnibus-Fix.exe || exit /b 1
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
