@echo off
setlocal
rem Run from an x86 developer prompt after building Release.
cd /d "%~dp0..\build\Release" || exit /b 1
cl /nologo /std:c++17 /O2 /MT /EHsc /I. /Fepresentation-check.exe ^
    ..\..\steam\tests\presentation-check.cpp ..\..\steam\render\gpu.cpp ^
    d3d11.lib dxgi.lib user32.lib || exit /b 1
presentation-check.exe %*
exit /b %errorlevel%
