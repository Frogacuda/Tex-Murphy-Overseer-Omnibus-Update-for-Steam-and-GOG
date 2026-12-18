param([string]$Tag = '')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$source = Join-Path $root 'build\Release\candidate'
$guide = Get-Content -LiteralPath (Join-Path $source 'Overseer-Readme.txt') -TotalCount 2
if ($guide[1] -notmatch '^Omnibus Fix (\d+\.\d+\.\d+(?:-rc\.\d+)?) for Windows$') { throw 'Invalid version in player guide' }
$version = $Matches[1]
if ($Tag -and $Tag -cne "v$version") { throw "Tag $Tag differs from v$version" }
$dest = Join-Path $root "build\release-assets\$version"
New-Item -ItemType Directory -Force -Path (Split-Path $dest) | Out-Null
& (Join-Path $PSScriptRoot 'Package.cmd') $dest
if ($LASTEXITCODE) { throw 'Release package verification failed' }
if ($env:GITHUB_OUTPUT) { "version=$version" | Out-File -FilePath $env:GITHUB_OUTPUT -Encoding utf8 -Append }
