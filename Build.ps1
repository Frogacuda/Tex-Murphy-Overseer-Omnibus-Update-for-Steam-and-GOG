# Run in PowerShell 7 with an x86 Visual Studio developer environment.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$InputRoot,
    [Parameter(Mandatory)][string]$Mpeg2,
    [Parameter(Mandatory)][string]$Ac3
)
$ErrorActionPreference = 'Stop'
function Invoke-Checked([string]$Program) {
    & $Program @args
    if ($LASTEXITCODE) { throw "$Program failed ($LASTEXITCODE)" }
}
$inputs = (Resolve-Path -LiteralPath $InputRoot).Path
$mpeg = (Resolve-Path -LiteralPath $Mpeg2).Path
$audio = (Resolve-Path -LiteralPath $Ac3).Path
if ($env:VSCMD_ARG_TGT_ARCH -ne 'x86') { throw 'Use the x86 Visual Studio developer prompt.' }
Push-Location $PSScriptRoot
try {
    Set-Location steam
    $compiler = Join-Path $inputs 'toolchains/vc42/CL.EXE'
    $work = (New-Item -ItemType Directory -Force work).FullName
    & ../legacy/Compile.ps1 -Compiler $compiler -OutDir $work
    Invoke-Checked $compiler /nologo /c /Od /Ob1 /G5 /Gy /J /Oi SteamMedia.cpp
    foreach ($module in 'SteamBridge.asm','SteamDelta.asm','SteamTables.asm') {
        Invoke-Checked ml.exe /c /nologo /coff /Cx $module
    }
    Invoke-Checked node assemble.cjs
    Set-Location render
    Invoke-Checked ./build.cmd
    & ./native/Build-Native.ps1 -Mpeg2 $mpeg -Ac3 $audio
} finally {
    Pop-Location
}
