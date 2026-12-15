# Reference files

## US retail DVD

[DVD-US-source.zip](DVD-US-source.zip) contains 389 C++ files, headers, inline implementations and assembly files from the recovered US DVD edition. These are reconstructed sources. The archive preserves the original paths and contents for historical reference. The active build reads `legacy/` for shared routines and `steam/` for the release-specific code and resources. It never extracts this archive.

## HQ music

Run `./Join-Music.ps1` from the repository root in PowerShell 7. The script joins HQMUSIC.zip.001 through .003, verifies the SHA-256 digest and writes archives/HQMUSIC.zip. Only the three parts are tracked.

Extract the joined ZIP beside Overseer-Omnibus-Fix.exe. It supplies eight stereo FLACs, credits and the license in DATA/HQMUSIC. The player resolves that folder relative to its executable regardless of the launch directory. A missing recording falls back to MIDI when available.

Keep the sample pack private pending publisher clearance. Both archives are optional for building the game.
