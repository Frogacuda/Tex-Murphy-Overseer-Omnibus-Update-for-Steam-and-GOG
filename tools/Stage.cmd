@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0.." || exit /b 1
set "dest=build\%~1"
cd "%dest%" || exit /b 1
set "native=..\..\steam\render\native"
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
