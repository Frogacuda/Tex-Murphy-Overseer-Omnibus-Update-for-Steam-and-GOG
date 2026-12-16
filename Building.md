# Building Omnibus for Windows

Use PowerShell 7 in an x86 Visual Studio developer prompt. Install the C++17 compiler, x86 MASM, Windows SDK with fxc, Git and Node.js 18 or newer. The runtime targets x86 with SSE2 and Direct3D 11.

## External inputs

- InputRoot contains the licensed Visual C++ 4.2 compiler under `toolchains/vc42` and its matching CRT sources and headers under `toolchains/vc42-sources/CRT/SRC` and `toolchains/vc42-sources/INCLUDE`.
- Check out [Ittiam libmpeg2](https://github.com/ittiam-systems/libmpeg2) at 57a679f1e252b2c1f97e32dcdea968837b68aa73 and [codec-ac3](https://github.com/pschatzmann/codec-ac3) at b0fc07e0acf674f38d3d90accd1089c6b19b5e32. The build exports these commits into a fresh directory. Local codec edits are ignored. The FLAC reader is checked in.

## Build

```powershell
./Build.ps1 -InputRoot 'D:/OverseerInputs' -Mpeg2 'D:/Code/libmpeg2' -Ac3 'D:/Code/codec-ac3'
```

The build uses the sources, link maps and resource data in this checkout. It requires no original game executable, DVD image, installed game or previously generated objects. Run the executable alongside the installed game data to play.

Use the directory printed by the completed build when packaging.

## Source layout

- `legacy/units.json` lists the compiler options for each translation unit. Several routines share a file and use different preprocessor definitions.
- `legacy/symbols.json` and `steam/results/placements.json` connect compiled symbols to the fixed game layout. Changes that alter a function’s size may require updating the corresponding layout or moving the implementation into the modern runtime.
- `steam/data/` supplies initialized data, import names, link maps and the Windows resource tree. Keep these files with the sources.
- The optional archives do not participate in the build.

## Package

```powershell
./Package.ps1 -BuildDir './build/native-<guid>' -Destination 'D:/Releases/1.0.2'
```

The packager checks the executable imports and compares the release labels in the player guide and decoder notices. It verifies the file list and SHA-256 hashes before and after ZIP extraction. It refuses to overwrite an existing package. The executable has an embedded manifest. Ship the readme and decoder notices with it.

## Optional music

Run `./Join-Music.ps1` to reconstruct the [HQ music ZIP](archives/README.md). It stays separate from the player package.
