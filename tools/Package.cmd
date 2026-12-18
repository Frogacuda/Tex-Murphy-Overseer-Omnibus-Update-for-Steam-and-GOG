@echo off
setlocal EnableExtensions DisableDelayedExpansion
if "%~1"=="" (
    echo Usage: tools\Package.cmd new-output-directory
    exit /b 1
)
set "dest=%~f1"
cd /d "%~dp0..\build\Release" || exit /b 1
if exist "%dest%" (
    echo Use a new directory for each release.
    exit /b 1
)
OmniBuild.exe verify candidate tested.sha256 || exit /b 1
set "stage=package-%random%-%random%"
set "zip=Overseer-Omnibus-Fix.zip"
mkdir "%stage%" || exit /b 1
mkdir "%stage%\verify" || exit /b 1
tar.exe -a -cf "%stage%\%zip%" -C candidate Overseer-Omnibus-Fix.exe Changes.txt MPEG2-LICENSE.txt MPEG2-NOTICE.txt AC3-LICENSE.txt Overseer-Readme.txt || exit /b 1
tar.exe -xf "%stage%\%zip%" -C "%stage%\verify" || exit /b 1
OmniBuild.exe verify "%stage%\verify" tested.sha256 || exit /b 1
mkdir "%dest%" || exit /b 1
copy /b "%stage%\%zip%" "%dest%\%zip%" >nul || exit /b 1
fc /b "%stage%\%zip%" "%dest%\%zip%" >nul || exit /b 1
OmniBuild.exe hash "%dest%\%zip%" >"%dest%\%zip%.sha256" || exit /b 1
echo Verified "%dest%\%zip%"
