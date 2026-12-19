# Building Omnibus for Windows

Install Visual Studio 2022 or newer with Desktop development with C++, MSVC x86 tools, and a recent Windows 10 or 11 SDK with C++/WinRT and fxc. Put Git for Windows and Windows tar.exe on PATH. The build uses the checked-in source, layout maps and resources. It requires no installed game, original executable, disc image, VC++ 4.2, Node.js or PowerShell.

## Build and run

Open `Overseer.sln`, choose **Win32** and build **Release** or **Debug**. From a Visual Studio developer command prompt you can also run

```bat
msbuild Overseer.sln /p:Configuration=Release /p:Platform=Win32
msbuild Overseer.sln /p:Configuration=Debug /p:Platform=Win32
```

The solution runs `tools\Build.cmd` and builds its native C++20 helper in each configuration. Outputs go to `build\Release\candidate` and `build\Debug\candidate`. Each build refreshes its candidate and checksum list. Clean removes that configuration's build directory. Keep tested releases elsewhere.

For F5, copy your own installed game files into an ignored `play` directory beside the solution, with `play\DATA` and the other installed files at their usual relative paths. Rebuild after creating it. The build copies only `Omnibus-Debug.exe` or `Omnibus-Release.exe` there. The debugger uses that folder as the working directory. The game still uses the current Windows user's settings.

Debug disables optimization and emits a full PDB for the modern C++ services. Keep `build\Debug\Overseer-Omnibus-Fix.pdb` in place while debugging. The fixed-layout C++ methods and codecs retain their normal optimization settings.

## Decoder sources

On first build Git retrieves [Ittiam libmpeg2](https://github.com/ittiam-systems/libmpeg2) and [codec-ac3](https://github.com/pschatzmann/codec-ac3) at the exact commits in `tools/Dependencies.cmd`. Subsequent builds export those commits from `build/deps` offline. To prepare an offline machine, copy that entire cache from a completed build of the same revision. The helper checks hashes of seven generated decoder files. The FLAC reader is included in the checkout.

## Source and layout

The target is Win32 with SSE2 and Direct3D 11. The game uses fixed x86 addresses for callbacks, shared records and dispatch tables. MSVC compiles the game and host code. The build does not use an executable, a disc image or a historical assembly listing as a template.

- `steam/methods.cpp` compiles the game and UI methods into individual COFF sections. `steam/layout/methods.json` declares each address, capacity and symbol. It also maps named data and per-caller service targets. When a symbol has more than one address, specify the target in the caller's `calls` map.
- C++ canvas spans handle pixel conversion, masking, blending and scaling directly. The renderer needs no runtime code generation.
- `tools/Placement.h` starts with empty code storage, checks section sizes and overlaps, resolves relative calls and emits relocation sites for absolute operands. The hash in `game.fixups` ties the sites to the generated `game.text` for that build.
- The build helper derives six empty COFF sections from the layout and runtime start address. LINK uses these slots to assign section indices for the host PDB. The image builder checks their addresses and contents before replacing them. MSVC links the host with the current runtime, codecs and services.
- `tools/Image.h` combines these outputs with the initialized data, resources and static relocations under `steam/data`. `tools/Bindings.inc` assigns service addresses and handles interior entry points. A redirected routine can still have live code after its first jump. Check those entries before removing a block.
- `tools/Audit.h` inspects the resulting executable, including imports, memory protections, runtime entries and the embedded manifest.

### Finding an implementation

- Start with [game methods](steam/methods.cpp) for fixed-layout code and [host bindings](tools/Bindings.inc) for redirected calls. [game.cpp](steam/render/game.cpp) assembles the host adapters in dependency order. Its included files share declarations and compile as one unit.
- Under [render](steam/render), session and scripts own state transitions. Puzzles, inventory, panels, widgets and settings handle interaction. World prepares geometry for [gpu.cpp](steam/render/gpu.cpp). Canvas handles readable pixel buffers, compositor combines layers, and media connects dialogue to native playback.
- [Audio adapters](steam/audio/adapter.cpp) connect game cues to the [mixer](steam/audio/mixer.cpp) and [output](steam/audio/output.cpp). Score events enter through [music.cpp](steam/midi/music.cpp).
- Use [named addresses](steam/game-addresses.h) with the [Win32 helpers](steam/game-abi.h). A pointer slot can change across sessions. Access the inline profile directly. Keep record checks beside the [canvas](steam/render/canvas/canvas-record.h) and [cue](steam/audio/cue-layout.inl) definitions.
- Record potential replacements and required scene checks in the [modernization review](Modernization.md).

## Regression tests

Both configurations run standalone tests for GIF decoding, puzzle cues, segment allocation, runtime services, animation and sound. The runtime tests check normal and exceptional cleanup across a separately compiled C++ callback frame. They compare IA32 math calls against indirect CRT calls across 8,193 inputs. Tests run without installed game files. The mixer check exercises packet completion, cancellation, drain and spatial orientation at 44.1 and 48 kHz. To check installed audio as well, pass one or more SQSH files such as `DATA\R03\R03.008` to `build\Release\mixer-check.exe`. The test renders to memory.

Run `build\Release\OmniBuild.exe audit build\Release\Overseer-Omnibus-Fix.exe` from the checkout to repeat the executable audit. For a clean build, keep only the pinned dependency cache under `build/deps` or allow the first build to fetch the dependencies.

## Automated Windows builds and publication

GitHub Actions runs the Release build and its tests on pushes and pull requests to main, on version tags and on manual runs. Download the Overseer-Win32 artifact for the player ZIP and SHA-256 file. A pushed version tag also creates a draft GitHub release. The release job alone can write to the repository.

For each release, update the version in the player guide, decoder notices, manifest, startup log and README. Add matching release notes under distribution using the tag as the filename, such as v1.2.0.md. Tag the tested commit with the same version prefixed by v. A mismatch with the player guide fails packaging.

To reproduce the unsigned package locally after a Release build, run the following in PowerShell from the repository root.

```powershell
.\tools\Package.ps1 -Tag v1.2.0
```

The packager requires a new output directory under build/release-assets for each version. It checks the candidate against the tested hashes, audits the executable and verifies all six files after extracting the ZIP.

For publisher signing, extract the verified ZIP to a separate staging directory. Sign and timestamp the final executable there with the publisher's certificate. Verify the signature, test the signed program, then package those six files again and regenerate the ZIP checksum. The unsigned checksum only applies to the original ZIP. Keep signing credentials outside the source tree and the public build workflow.
