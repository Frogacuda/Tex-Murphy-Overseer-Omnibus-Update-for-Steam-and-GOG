![Tex Murphy: Overseer — Omnibus Patch for Bugfix, Compatibility & Remaster](.github/overseer-omnibus.png)

# Tex Murphy: Overseer Omnibus Update and Bugfix

**[Download the latest Omnibus Patch for Windows](https://github.com/Frogacuda/Tex-Murphy-Overseer-Omnibus-Update-for-Steam-and-GOG/releases/latest/download/Overseer-Omnibus-Fix.zip)**

[Release notes and previous versions](https://github.com/Frogacuda/Tex-Murphy-Overseer-Omnibus-Update-for-Steam-and-GOG/releases)

**1.3.5 for Windows**

This repo builds a replacement executable for the Steam, GOG and original US DVD versions of Tex Murphy Overseer in order to address a wide number of compatibility issues and bugs, and to rehabilitate the game's technical foundation so that it can be enjoyed on modern PCs. It was created by first rebuilding the original retail code from the DVD-Rom edition of the game, as well as the Steam distro through byte-matched decompilation. Once verified source code was recovered, select systems like rendering, sound, and video playback were rebuilt from scratch to leverage modern Windows configurations and performance targets. Foundational timing, interaction, animation and gameplay systems were audited and a large number of errors corrected. Safeguards against unthrottled gameplay loops help to reduce the presentation of any yet-unidentified bugs related to the increased performance of modern PCs. Community playtesting has helped to identify a number of additional bugs that have been addressed and ensure compatibility on a variety of configurations.

These replacement systems also offer some meaningful quality and feature upgrades: Modern 16:9 and widescreen displays are supported, rendering includes image quality enhancements, video playback preserves full frame rate and resolution, sound is mixed at a higher quality with a more natural distance fall off, and pre-recorded music is supported with a sample arrangement included.

Care has been taken not to reverse engineer third-party dependencies; the new audio system is a clean room replacement based on the game's source and public documentation. It is not an exact replica of RSX, but it offers the same core feature set with some modest improvements.

This repo contains no AI-generated assets, using only the pre-existing game assets from the original title and manually written text strings as needed, and should not require any disclosure per Steam's policy. AI-assistance was used for coding-related tasks only, including a full decompilation of the original binary. Third party dependencies like RSX were not decompiled or reverse engineered, in favor of clean room replacements. 

This source tree builds a side-by-side update executable based on the Windows Steam edition of Overseer (app 302370, build 478885). The original installation supplies the game data, artwork, fonts, movies and music. The update replaces obsolete PC services while retaining the original scripts, puzzles, dialogue and save format.

NOTE: While this is designed as a potential replacement for OVERSEER.EXE, both Steam and GOG currently launch the title with Windows 95 compatibility mode, which creates problems. Either disable this behavior before renaming the file, or leave the distinctly named file in the game directory and launch it directly to bypass this.



## Playing

Extract the player ZIP beside the original executable. Launch **Overseer-Omnibus-Fix.exe** directly. Keep its filename so compatibility settings attached to OVERSEER.EXE do not follow it. Back up saves before testing.

**Original US DVD** owners can extract the same ZIP to a writable folder. Insert the disc or mount its image and start **Overseer-Omnibus-Fix.exe**. It copies missing support files automatically. Keep the disc available during play.

[Player guide](distribution/Overseer-Readme.txt)

## What changes

| Area | Original limitation | Update |
|---|---|---|
| Display | Obsolete graphics drivers and fixed screen modes | Direct3D 11 hardware or WARP, monitor selection, native borderless presentation, windowed and exclusive modes, and per-monitor DPI support. |
| World | Low-resolution output and missing transparent textures | Adaptive Wide or Original 4:3, animated textures, keyed transparency, optional filtering, hardware anisotropy and multisampling. |
| Interface | Fixed panel positions and overlapping saved backgrounds | Proportional artwork, edge-anchored panels, full-height puzzle and inspection screens, and independent speech overlays. |
| Movies | External playback components and uneven field delivery | Built-in MPEG-2 and AC-3 playback, authored field order, bicubic scaling, deblocking, shadow correction and movie-clock subtitles. |
| Sound | Intel RSX and separate output devices | A shared WASAPI mixer keeps positional effects, narration, movies and optional recorded music on the same output. Playback continues silently during device changes. |
| Music | Legacy score drivers | Dynamic score events use Windows MIDI or compatible recordings. The player ZIP contains no recordings. |
| Timing | Truncated intervals and unrestricted polling | Monitor-paced room updates, elapsed-time animation, preserved timer fractions and more precise movement around walls and corners. |

## Optional HQ music

Extract the assembled [music ZIP](https://github.com/Frogacuda/Tex-Murphy-Overseer-Omnibus-Update-for-Steam-and-GOG/releases/download/v1.3.3/HQMUSIC.zip) beside the executable. The recordings go in `DATA\HQMUSIC` under that directory. Choose **HQ Remastered** under Config > Audio. Without the pack the game lists available MIDI devices. User-created music files are supported, but must align with the timing of the originals in order for dynamic transitions to work correctly. 

## Controls

Classic remains the default. Select **Modern** in Config > Keyboard for raw mouse look. Right-click or press Space to switch between interaction and movement. Movement Toggle is remappable. W/S move forward and back, A/D strafe, and unassigned arrow keys provide the same actions. Ctrl toggles crouch. The mouse wheel and keyboard both control pitch. See the player guide for sensitivity and vertical inversion.

## Source

[Build instructions](Building.md) · [Runtime design](Design.md) · [Puzzle timing](Puzzle-Timing.md) · [Optional music archive](archives/README.md)

The build uses the included source and layout files. Playing requires a licensed copy of the game. The new positional sound implementation uses the game's inputs and public documentation. It contains no Intel RSX implementation. The legacy game source includes statically linked runtime routines that require publisher review before redistribution.

The interface uses the game's existing artwork and fonts. Asset changes require owner-supplied material. No generated art is included.
