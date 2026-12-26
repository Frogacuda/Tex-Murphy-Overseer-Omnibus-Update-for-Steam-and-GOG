# Building Omnibus for Windows

Install Visual Studio 2022 or newer with Desktop development with C++, MSVC x86 tools, and a recent Windows 10 or 11 SDK with fxc. Put Git for Windows and Windows tar.exe on PATH. The build uses the checked-in source, game records and resources. It requires no installed game, original executable, disc image, VC++ 4.2, Node.js or PowerShell.

## Build and run

Open `Overseer.sln`, choose **Win32** and build **Release** or **Debug**. From a Visual Studio developer command prompt you can also run

```bat
msbuild Overseer.sln /p:Configuration=Release /p:Platform=Win32
msbuild Overseer.sln /p:Configuration=Debug /p:Platform=Win32
```

The solution builds a native C++ application. `tools\Build.cmd` invokes the same project for continuous integration. `tools\Prepare.cmd` runs the regression checks and prepares the data, decoder and shader inputs. MSVC compiles the player and LINK produces `Overseer-Omnibus-Fix.exe` with the application manifest embedded. `tools\Stage.cmd` checks the executable and copies it unchanged into `build\Release\candidate` or `build\Debug\candidate` with the notices and guide. Keep tested releases outside the build tree.

After a Release build, run `tools\Check-Presentation.cmd` from an x86 developer prompt to test the compositor offscreen with WARP. Add `hardware` to repeat the checks on the default adapter. Check the reported renderer because unavailable hardware falls back to WARP. The test uses synthetic data and needs no installed game. It checks the six lab tile rectangles, inspections, responsive controls, held puzzle narration, menus and film overlays.

For F5, copy your own installed game files into an ignored `play` directory beside the solution, with `play\DATA` and the other installed files at their usual relative paths. Rebuild after creating it. The build copies only `Omnibus-Debug.exe` or `Omnibus-Release.exe` there. The debugger uses that folder as the working directory. The game still uses the current Windows user's settings.

Debug disables optimization and emits a full PDB for the modern C++ services. Keep `build\Debug\Overseer-Omnibus-Fix.pdb` in place while debugging. The game methods and codecs retain their normal optimization settings.

## Decoder sources

On first build Git retrieves [Ittiam libmpeg2](https://github.com/ittiam-systems/libmpeg2) and [codec-ac3](https://github.com/pschatzmann/codec-ac3) at the exact commits in `tools/Dependencies.cmd`. Subsequent builds export those commits from `build/deps` offline. To prepare an offline machine, copy that entire cache from a completed build of the same revision. The helper checks hashes of seven generated decoder files. The FLAC reader is included in the checkout.

## Source and linking

The target is Win32 with SSE2 and Direct3D 11. Add ordinary C++ files to `Overseer.vcxproj`. New helpers can call each other directly. Only adapters that implement an existing game interface need to know its numeric identifiers or calling conventions.

- `steam/methods.cpp` uses optimized IA32 arithmetic in both configurations. The Debug build adds source information. `steam/game/services.inc` names ABI-compatible aliases, including the Windows SDK imports. Check argument order, register use, stack cleanup and return values before adding an alias.
- `steam/data` contains packed state, constants and dispatch records. See [game records](steam/data/README.md) for their source format. `tools/Tables.h` compiles data only. LINK resolves the symbols and owns all executable sections, imports, relocations and debug locations.
- `steam/Overseer.def` preserves public names and ordinals. `steam/preferences.rc` contains editable control definitions. `steam/data/windows.res` supplies the remaining Windows resources.
- `tools/Audit.h` reads the linked player and the staged copy to check exports, imports, memory protections and the embedded manifest.

### Finding an implementation

- Start with [game methods](steam/methods.cpp) for C++ implementations and [service aliases](steam/game/services.inc) for calls into the host. [game.cpp](steam/render/game.cpp) assembles the host adapters in dependency order. Its included files share declarations and compile as one unit.
- Under [render](steam/render), session and scripts own state transitions. Puzzles, inventory, panels, widgets and settings handle interaction. World prepares geometry for [gpu.cpp](steam/render/gpu.cpp). Canvas handles readable pixel buffers, compositor combines layers, and media connects dialogue to native playback.
- [Audio adapters](steam/audio/adapter.cpp) connect game cues to the [mixer](steam/audio/mixer.cpp) and [output](steam/audio/output.cpp). Score events enter through [music.cpp](steam/midi/music.cpp).
- Use [named identifiers](steam/game-addresses.h) with the [Win32 helpers](steam/game-abi.h). A pointer slot can change across sessions. Access the inline profile directly. Keep record checks beside the [canvas](steam/render/canvas/canvas-record.h) and [cue](steam/audio/cue-layout.inl) definitions.
- Record potential replacements and required scene checks in the [modernization review](Modernization.md).

## Regression tests

Before staging, both configurations link a separate console test with the player objects. The test runs script commands through the game dispatch table, checks conversation labels and resumption, and substitutes a recording callback for each puzzle launcher. It exercises board placement, completion flags, brain movement and chess menu decoding without opening a window or using player files.

The linked checks also cover timer ownership and pause behavior, dialog controls, rotation of asymmetric images, drawing order and exact save bytes for all 13 board definitions. Synthetic save tests check that a failed load leaves the current session intact.

To exercise the installed English game's data, run the following from the checkout with your own installation path and save names.

```powershell
.\build\Release\script-check.exe "D:\Games\Overseer" games\PLAYER.001
```

The installation path alone tests the opening credits skip and enables checks of English, French and German caption records in an examination, a room and a movie. Each additional argument names an existing 8,192-byte save relative to that directory. The test reads the save, previews it and compares the loaded payload byte for byte with migration disabled. It uses temporary files in the working directory and leaves player files unchanged.

The settings test uses a temporary profile to check first-launch import, save and cancel, missing monitors, and hardware preferences in software mode. It leaves the player's Tex.ini untouched. Both configurations also run standalone tests for GIF decoding, puzzle cues, segment allocation, runtime services, animation and sound. The runtime tests check normal and exceptional cleanup across a separately compiled C++ callback frame. They compare IA32 math calls against indirect CRT calls across 8,193 inputs. Tests run without installed game files. The mixer check exercises packet completion, cancellation, drain and spatial orientation at 44.1 and 48 kHz. To check installed audio as well, pass one or more SQSH files such as `DATA\R03\R03.008` to `build\Release\mixer-check.exe`. The test renders to memory.

Run `build\Release\script-check.exe` to repeat the Release check. The console test stays out of the player package.

Run `build\Release\OmniBuild.exe audit build\Release\Overseer-Omnibus-Fix.exe` from the checkout to repeat the executable audit. For a clean build, keep only the pinned dependency cache under `build/deps` or allow the first build to fetch the dependencies.

## Automated Windows builds and publication

GitHub Actions runs the Release build and its tests on pushes and pull requests to main, on version tags and on manual runs. Download the Overseer-Win32 artifact for the player ZIP and SHA-256 file. A pushed version tag also creates a draft GitHub release. The release job alone can write to the repository.

For each release, update the version in the player guide, decoder notices, manifest, startup log and README. Add matching release notes under distribution using the tag as the filename, such as v1.3.5.md. Tag the tested commit with the same version prefixed by v. A mismatch with the player guide fails packaging.

To reproduce the unsigned package locally after a Release build, run the following in PowerShell from the repository root.

```powershell
.\tools\Package.ps1 -Tag v1.3.5
```

The packager requires a new output directory under build/release-assets for each version. It checks the candidate against the tested hashes, audits the executable and verifies all six files after extracting the ZIP.

For publisher signing, extract the verified ZIP to a separate staging directory. Sign and timestamp the final executable there with the publisher's certificate. Verify the signature, test the signed program, then package those six files again and regenerate the ZIP checksum. The unsigned checksum only applies to the original ZIP. Keep signing credentials outside the source tree and the public build workflow.
