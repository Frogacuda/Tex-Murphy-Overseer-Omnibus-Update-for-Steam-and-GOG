TEX MURPHY - OVERSEER
Omnibus Fix 1.3.4 for Windows

This update uses installed data or the original US retail DVD. The program is based on the
Steam edition. It includes the video decoder and requires no codec pack,
Intel RSX, Glide wrapper or separate MIDI driver.

REQUIREMENTS

Windows 7 SP1 or newer with Direct3D 11, an SSE2-capable processor and
the installed game data or US DVD. Windows 10 or 11 is recommended. See the testing
notes below.

INSTALL

1. Close Overseer and open the game folder containing OVERSEER.EXE.
   Back up your saves and any files that share names with the ZIP contents.
2. Extract the entire ZIP into that folder. Keep OVERSEER.EXE in place.
3. Run Overseer-Omnibus-Fix.exe directly or create a shortcut to it.
   Existing Steam and GOG shortcuts may still launch the original program.

Keep the new filename to avoid Windows 95 compatibility settings tied to
the original program path. The game needs write access to its save folder.

US DVD

Extract the patch to a writable folder. Insert the original US DVD or
mount its image. Run Overseer-Omnibus-Fix.exe to copy missing support
files. Keep the disc mounted during play. To play without it, copy the
entire DATA folder from the DVD to the same folder after first launch.
Preserve any existing optional content in DATA. Use -dvd to
request disc playback even when local data is available.

UPGRADING FROM EARLIER VERSIONS

Replace the previous Omnibus files with the files in this ZIP. Existing
saves and settings use the same format. If conversation choices were
missing, load your save in 1.3.4 and speak to the character again.

To rotate the grille from Slade's briefcase, hold the left mouse button
on the grille and press the left or right arrow key. Release to place it.

DISPLAY

The default is a borderless window at desktop resolution. Adaptive Wide
expands the room view and keeps interface proportions. Choose Original 4:3
for the classic frame. Restart the game after changing the aspect ratio.
Movies retain their shape and fit without cropping. Brightness affects
the whole picture. The midpoint restores the original level.

Advanced Preferences offers a hardware renderer and a software fallback.
Turn off Trilinear for sharp, unfiltered textures. Anisotropy requires
filtering. Software rendering disables anisotropy and multisampling.

CONTROLS

Choose Classic or Modern in Config > Keyboard and press OK. Classic is
the default. Each layout keeps its own bindings. The Modern layout and
the selected scheme are shared across player profiles.

In Modern, press the right mouse button or Space to switch between
pointing and mouse look. You can reassign Movement Toggle. W/S move
forward and back, A/D strafe, and the arrow keys do the same unless
assigned elsewhere. Tap Ctrl to crouch or stand.

Modern mouse look reads raw mouse movement. To adjust it, close the
game and edit the [Controls] section of %LOCALAPPDATA%\Overseer\Tex.ini.
MouseSensitivity=100 sets the default speed. Values from 1 to 400 are
percentages. InvertY=1 reverses vertical movement. Use 0 to restore it.
These settings leave pointer movement and Classic controls unchanged.

During exploration, scroll the wheel to look up or down. The keyboard
uses the active player's pitch bindings, which may vary by profile.

SOUND

Stereo is the default. For a surround system, configure the speakers in
Windows before launching, then choose 5.1 Surround in Advanced Preferences
and press OK. Positional sounds follow the camera. Narration stays centered.
Movies use their original surround mix when available. Stereo movies play
through the front pair. Unsupported devices fall back to stereo.

Select a Windows MIDI device in Audio for music. The game runs without
a MIDI device. Optional recordings are distributed separately.

TESTING NOTES

GOG installations, Windows 7 and physical 5.1 output still need testing.
If the audio device disconnects, dialogue should continue. Sound should resume
on the Windows default output when available. After a graphics driver
reset the game can fall back to borderless mode or software rendering.

When reporting a problem, include the scene, display mode, audio device
and steps to reproduce it. Local logs are in %LOCALAPPDATA%\Overseer
under Omnibus.log and Omnibus.previous.log. Nothing is uploaded.

RESTORE

Launch the original OVERSEER.EXE to use the previous version. To uninstall
the fix, close the game, remove only files added by this package and restore
any files you backed up. Keep your saves.

SETTINGS

Your settings are in %LOCALAPPDATA%\Overseer\Tex.ini. On first launch the
update imports Tex.ini and Sentry.ini from the game folder and the previous
%LOCALAPPDATA%\Overseer-Presentation.ini. These files stay intact. Saved
games stay in their existing folders.

To repeat the import, close the game and rename the new Tex.ini as a backup.
To reset only display, speaker layout and MIDI output, back up the new file
and remove its [Presentation] and [Audio] sections while the game is closed.

THIRD-PARTY SOFTWARE

The program includes MPEG-2, AC-3 and FLAC decoding. Keep Changes.txt,
MPEG2-LICENSE.txt, MPEG2-NOTICE.txt and AC3-LICENSE.txt with the program.
The FLAC reader is dr_flac by David Reid (MIT-0).
