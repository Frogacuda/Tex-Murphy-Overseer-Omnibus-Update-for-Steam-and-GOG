# Build native playback from the game code, compiled shaders and pinned decoder sources.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Mpeg2,[Parameter(Mandatory)][string]$Ac3)
$ErrorActionPreference='Stop'
if($env:VSCMD_ARG_TGT_ARCH -ne 'x86'){throw 'Use the x86 Visual Studio developer prompt.'}
$root=(Resolve-Path "$PSScriptRoot/../../..").Path
$stage=Join-Path $root ('build/native-'+[guid]::NewGuid())
New-Item -ItemType Directory $stage |Out-Null
Write-Host "Build directory $stage"
function Export-Codec([string]$Source,[string]$Revision,[string]$Name){
 if((git -C $Source rev-parse HEAD) -ne $Revision){throw "Wrong revision for $Name"}
 $archive=Join-Path $stage "$Name.zip"
 git -C $Source archive --format=zip --output=$archive $Revision
 if($LASTEXITCODE){throw "Cannot export $Name"}
 Expand-Archive -LiteralPath $archive -DestinationPath (Join-Path $stage $Name)
}
Export-Codec $Mpeg2 '57a679f1e252b2c1f97e32dcdea968837b68aa73' ittiam
Export-Codec $Ac3 'b0fc07e0acf674f38d3d90accd1089c6b19b5e32' ac3
Get-ChildItem $PSScriptRoot -File | Copy-Item -Destination $stage
Push-Location $stage
try{
 ./prepare.ps1
 ./mkapi.ps1
 ./patch.ps1
 ./window.ps1
 # Pin the complete generated files, including selector and API changes.
 # A missing or unexpectedly broad substitution must fail before compilation.
 $expected = @{
    'api.inc' = '65bde01958b23e416fa110822f34a2c28d3eb58b534c8969eb3458acc4c898f5'
    'select_video.c' = 'dacc7ae05754662fa9003970f949d5306b74cfcd31fdb9dfbb39cab20e3dcea4'
    'select_fields.c' = '38eea4150466070dc382db0877d42f034f073fdcf13c1e29e7f3037717103f08'
    'select_sse.c' = 'b02320c926e3f9fe730440652ea1c2c8be64e7dce7ba9d430cc61748fc90b08b'
    'recovered.c' = 'e012f7fed875d8f876861afd4eda9cb7e281a2f9a5bdb0375f6a22d73b705532'
    'audio-v2/decoder/AC3Imdct.h' = 'fb5c1b1d546ef774205c59737053a574b5f0e2f4ae02859be179126b65495071'
    'files.rsp' = '45c4f6fa64ab2cee358db58a64179f4b3b3115ffda5353fa7c2e66af9e03c84c'
 }
 foreach ($name in $expected.Keys) {
    $text = [IO.File]::ReadAllText((Join-Path $stage $name)).Replace("`r`n","`n")
    $digest = [Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($text))
    if ([Convert]::ToHexString($digest) -ne $expected[$name]) { throw "Unexpected generated decoder file $name" }
 }
 New-Item -ItemType Directory native|Out-Null
 & ./integrate.cmd
 if($LASTEXITCODE){throw 'Native link failed'}
 $out=Join-Path $stage candidate
 New-Item -ItemType Directory $out |Out-Null
 $program='Overseer-Omnibus-Fix.exe'
 Copy-Item native/build/Overseer.Current.exe "$out/$program"

 Copy-Item ittiam/LICENSE "$out/MPEG2-LICENSE.txt"
 Copy-Item ittiam/NOTICE "$out/MPEG2-NOTICE.txt"
 Copy-Item ac3/LICENSE "$out/AC3-LICENSE.txt"

 Copy-Item Changes.txt $out
 Copy-Item "$root/distribution/Overseer-Readme.txt" $out
 Get-ChildItem $out -File | Sort-Object Name | ForEach-Object {
     "$((Get-FileHash $_.FullName).Hash)  $($_.Name)"
 } | Set-Content "$stage/tested.sha256" -Encoding ascii
 Write-Host "Completed build $stage"
}finally{Pop-Location}
