param([string]$Compiler, [string]$OutDir)
$ErrorActionPreference='Stop'
Import-Module "$PSScriptRoot/Coff.psm1"
$units=@{}
$scratch=New-Item -ItemType Directory -Force -Path "$OutDir/obj"
$layout=Get-Content "$PSScriptRoot/symbols.json" -Raw | ConvertFrom-Json
$bodies=[Collections.Generic.List[object]]::new()
function Add-Routine($name,$address,$section) {
    $fixups=@(foreach($item in $section.Relocations) {
        @{at=$item.Offset;kind=$item.Type;name=$item.Symbol;local=$item.LocalValue}
    })
    $bodies.Add(@{va=$address;symbol=$name;body=[Convert]::ToBase64String($section.Bytes);fixups=$fixups})
}

# Compile each translation unit with its original calling convention and optimization flags.
foreach ($unit in (Get-Content "$PSScriptRoot/units.json" -Raw | ConvertFrom-Json)) {
    $source=$unit.id
    $sourcePath=Join-Path $PSScriptRoot $unit.file
    $object=Join-Path $scratch.FullName "$source.obj"
    $exceptionOptions=@($unit.options)
    & $Compiler /nologo /c /Od /Ob1 /Gy /G5 /J @exceptionOptions "/Fo$object" $sourcePath | Out-Host
    if ($LASTEXITCODE) { throw "Compilation failed for $source." }
    $coff = Read-CoffObject $object
    if ($source -eq 'retail-startup-arrays') {
        # Identify compiler-generated static initializer sections by their array relocation.
        $arrayInitializers = @{
            '?pairs581AA8@@3PAURetailPair@@A' = 'Initialize_pairs581AA8'
            '?pairs580820@@3PAURetailPair@@A' = 'Initialize_pairs580820'
            '?pairs57B9B0@@3PAURetailPair@@A' = 'Initialize_pairs57B9B0'
            '?pairs57BB20@@3PAURetailPair@@A' = 'Initialize_pairs57BB20'
            '?pairs57BA30@@3PAURetailPair@@A' = 'Initialize_pairs57BA30'
            '?transforms58A768@@3PAURetailTransform@@A' = 'Initialize_transforms58A768'
            '?transforms5893E8@@3PAURetailTransform@@A' = 'Initialize_transforms5893E8'
        }
        foreach ($symbol in $coff.RecordsByIndex.Values) {
            if ($symbol.Name -notlike '_$E*' -or $symbol.Section -lt 1) { continue }
            $section = Get-CoffSectionFromRecord $symbol $coff
            foreach ($fixup in $section.Relocations) {
                $alias = $arrayInitializers[$fixup.Symbol]
                if ($alias) { $coff.Symbols[$alias] = $symbol }
            }
        }
    }
    foreach ($symbol in $coff.Symbols.Keys) {
        if ($coff.Symbols[$symbol].Section -gt 0) { $units[$symbol] = $coff }
    }
}
$windows=@{}
foreach ($group in 'geometry','constructors','array') {
    $options=if($group -eq 'geometry'){'/Zl'}else{'/DOVERSEER_COMPARE_CONSTRUCTORS'}
    $file=if($group -eq 'array'){'window-array.cpp'}else{'window-geometry.cpp'}
    $object=Join-Path $scratch.FullName "$group.obj"
    & $Compiler /nologo /c /Od /Ob1 /Gy /G5 $options "/Fo$object" "$PSScriptRoot/$file" | Out-Host
    if($LASTEXITCODE){throw "Compilation failed for $group"}
    $windows[$group]=Read-CoffObject $object
}
foreach ($entry in $layout) {
    $name=$entry.symbol
    if ($entry.group -eq 'import') {
        # x86 absolute indirect jump via the imported function's IAT slot.
        $bodies.Add(@{va=$entry.va;symbol=$name;body=[Convert]::ToBase64String([byte[]](255,37,0,0,0,0));fixups=@(@{at=2;kind=6;name=$name;local=$null})})
        continue
    }
    $unit=if ($entry.group) {$windows[$entry.group]} else {$units[$name]}
    if(!$unit){throw "Missing translation unit for $name"}
    Add-Routine $entry.symbol $entry.va (Get-CoffSection $name $unit)
}
$SourceKit=Join-Path (Split-Path (Split-Path $Compiler)) 'vc42-sources'
$Scratch=$scratch.FullName
$manifest = Get-Content (Join-Path $PSScriptRoot 'retail-crt-functions.json') -Raw | ConvertFrom-Json -AsHashtable
$objects = New-Item -Force -ItemType Directory -Path (Join-Path $Scratch 'crt')
foreach ($group in ($manifest | Group-Object { if ($_.mode -eq "RecoveredMASM") { $_.symbol } else { $_.file + "|" + $_.mode } })) {
    $file = $group.Group[0].file
    $mode = $group.Group[0].mode
    $source = Join-Path $SourceKit "CRT/SRC/$file"
    $objectPath = Join-Path $objects.FullName ([IO.Path]::GetFileName($file) + $mode + '.obj')
    $asmOptions = @()
    if ($mode -eq "RecoveredMASM") {
        $source = Join-Path $PSScriptRoot $file
        $entry = $group.Group[0].symbol
        $objectPath = Join-Path $objects.FullName ($entry + ".obj")
        $asmOptions = @("/DBUILD_$entry")
    }
    if ($source.EndsWith('.ASM')) {
        if (!$assembler) {
            $assembler = (Get-Command ml.exe -ErrorAction SilentlyContinue | Select-Object -First 1).Source
            if (!$assembler) {
                $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
                $assembler = & $vswhere -latest -products '*' -find 'VC\Tools\MSVC\*\bin\Hostx64\x86\ml.exe' | Select-Object -First 1
            }
            if (!$assembler) { throw 'The VC4.2 assembly sources require the x86 Microsoft Macro Assembler (ml.exe).' }
        }
        & $assembler @asmOptions /c /nologo /coff /Cx /Zm /DQUIET '/D?QUIET' /Di386 /D_WIN32 /DWIN32 "/I$SourceKit/CRT/SRC" "/Fo$objectPath" $source | Out-Host
    } else {
        $options = @('/O2')
        if ($mode -eq 'NoIntrinsic') { $options += '/Oi-' }
        if ($mode -ne 'NoMBCS') { $options += '/D_MBCS','/D_MB_MAP_DIRECT' }
        & $Compiler /nologo /c @options /GB /Gy /GF /DWIN32 /DWINHEAP /D_CRTBLD "/I$SourceKit/CRT/SRC" "/I$SourceKit/INCLUDE" "/Fo$objectPath" $source | Out-Host
    }
    if ($LASTEXITCODE) { throw "CRT compilation failed for $source" }
    $object = Read-CoffObject $objectPath
    foreach ($item in $group.Group) {
        if ($item.storage -eq 3) {
            $symbols = @($object.RecordsByIndex.Values | Where-Object { $_.Name -ceq $item.symbol -and $_.Section -gt 0 -and $_.Value -eq 0 })
            if ($symbols.Count -ne 1) { throw "Ambiguous static CRT symbol $($item.symbol)" }
            $section = Get-CoffSectionFromRecord $symbols[0] $object
        } else { $section = Get-CoffSection $item.symbol $object }
        Add-Routine $item.symbol $item.va $section
    }
}
$bodies | ConvertTo-Json -Depth 5 -Compress | Set-Content -Encoding utf8NoBOM "$OutDir/objects.json"
