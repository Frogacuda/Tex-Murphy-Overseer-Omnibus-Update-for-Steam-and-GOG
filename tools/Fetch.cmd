@echo off
setlocal
rem Cache immutable Git objects. Export from the pinned commit on every build.
set "repo=%~1"
set "pin=%~2"
set "url=%~3"
set "target=%~4"
if not exist "%repo%\HEAD" git init --bare -q "%repo%" || exit /b 1
git --git-dir="%repo%" cat-file -e "%pin%^{commit}" 2>nul
if errorlevel 1 (
    echo Fetching %url% at %pin%
    git --git-dir="%repo%" fetch --no-tags --depth=1 "%url%" "%pin%" || exit /b 1
)
git --git-dir="%repo%" update-ref refs/heads/pinned "%pin%" || exit /b 1
git --git-dir="%repo%" archive --format=tar -o "%target%.tar" "%pin%" || exit /b 1
if not exist "%target%" mkdir "%target%" || exit /b 1
tar.exe -xf "%target%.tar" -C "%target%" || exit /b 1
exit /b 0
