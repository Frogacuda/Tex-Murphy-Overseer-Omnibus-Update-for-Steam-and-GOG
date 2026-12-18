@echo off
setlocal
cd /d "%~dp0.." || exit /b 1
if /i "%~1"=="Release" goto release
if /i "%~1"=="Debug" goto debug
exit /b 1
:release
if exist build\Release\ rd /s /q build\Release
exit /b %errorlevel%
:debug
if exist build\Debug\ rd /s /q build\Debug
exit /b %errorlevel%
