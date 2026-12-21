# Fail on direct calls to free functions through the x86 member-call adapter.
# Computed targets, argument widths and virtual dispatch still need separate review.
param([string]$Source = (Join-Path $PSScriptRoot '..\steam'))
$ErrorActionPreference = 'Stop'
$names = @{}
$entries = @{}
foreach ($line in Get-Content (Join-Path $Source 'data\callbacks.txt')) {
    if ($line -match '^([0-9a-f]+)\s+(\S+)') {
        $names[[Convert]::ToInt32($Matches[1],16)] = $Matches[2]
    }
}
foreach ($line in Get-Content (Join-Path $Source 'game-addresses.h')) {
    if ($line -match 'constexpr unsigned (\w+) = 0x([0-9a-f]+);') {
        $entries["gameEntry::$($Matches[1])"] = [Convert]::ToInt32($Matches[2],16)
    }
}
$pattern = '\binvoke(?:<[^;{}()]+>)?\s*\(\s*(0x[\da-fA-F]+|gameEntry::\w+)\s*,'
$checked = 0
$errors = 0
foreach ($file in Get-ChildItem -LiteralPath $Source -Recurse -File -Include *.inl,*.cpp,*.h,*.inc) {
    $text = [IO.File]::ReadAllText($file.FullName)
    foreach ($call in [regex]::Matches($text,$pattern)) {
        $key = $call.Groups[1].Value
        $address = if ($key.StartsWith('0x')) { [Convert]::ToInt32($key,16) } else { $entries[$key] }
        if ($null -eq $address -or !$names.ContainsKey($address)) { continue }
        ++$checked
        $name = $names[$address]
        if ($name -cmatch '^_|@@Y') {
            $row = $text.Substring(0,$call.Index).Split([char]10).Length
            Write-Warning ('{0}({1}) invokes free function {2} as a method' -f $file.FullName,$row,$name)
            ++$errors
        }
    }
}
if (!$checked) { throw 'No direct calls resolved. Check the source and callback tables.' }
if ($errors) { throw "$errors incompatible calls in $checked resolved calls." }
Write-Output "Checked $checked direct calls against the game callback table."
