@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~3"=="" exit /b 1
if /i "%~1"=="Release" goto config
if /i "%~1"=="Debug" goto config
echo Select Release or Debug.
exit /b 1
:config
cd /d "%~dp0.." || exit /b 1
set "builder=msbuild.exe"
if not "%~2"=="" set "builder=%~2\MSBuild\Current\Bin\MSBuild.exe"
"%builder%" Overseer.vcxproj /nologo /nr:false /verbosity:minimal /p:Configuration=%~1 /p:Platform=Win32
exit /b %errorlevel%
