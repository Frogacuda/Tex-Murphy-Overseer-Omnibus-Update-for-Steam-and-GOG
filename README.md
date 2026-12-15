# Tex Murphy: Overseer Omnibus

**1.0.1 for Windows**

Omnibus runs Overseer with the installed game data, original story scripts, artwork, fonts and save format. It replaces the display, video and sound services that required obsolete drivers and compatibility settings. The Windows build targets the Steam edition. GOG compatibility still needs testing.

## Playing

Extract the player ZIP beside the original executable. Launch **Overseer-Omnibus-Fix.exe** directly. Keep its filename so compatibility settings attached to OVERSEER.EXE do not follow it. Back up saves before testing.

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

Extract the assembled music ZIP beside the executable. The recordings go in `DATA\HQMUSIC` under that directory. Choose **HQ Remastered** under Config > Audio. Without the pack the game lists available MIDI devices.

## Controls

Classic remains the default. Select **Modern** in Config > Keyboard for raw mouse look. Right-click or press Space to switch between interaction and movement. Movement Toggle is remappable. W/S move forward and back, A/D strafe, and unassigned arrow keys provide the same actions. Ctrl toggles crouch. The mouse wheel and keyboard both control pitch. See the player guide for sensitivity and vertical inversion.

## Source

[Build instructions](Building.md) · [Runtime design](Design.md) · [Puzzle timing](Puzzle-Timing.md) · [Retail source and music archives](archives/README.md)

The build requires the original licensed inputs listed in the build instructions. The new positional sound implementation uses the game's inputs and public documentation. It contains no Intel RSX implementation. The legacy game source includes statically linked runtime routines that require publisher review before redistribution.

The interface uses the game's existing artwork and fonts. Asset changes require owner-supplied material. No generated art is included.
