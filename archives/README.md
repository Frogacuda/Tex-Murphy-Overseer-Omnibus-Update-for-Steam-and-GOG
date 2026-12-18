# Optional music archive

Run `./Join-Music.ps1` from the repository root in PowerShell 7. The script joins HQMUSIC.zip.001 through .003, verifies the SHA-256 digest and writes archives/HQMUSIC.zip. Only the three parts are tracked.

Extract the joined ZIP beside Overseer-Omnibus-Fix.exe. It supplies eight stereo FLACs, credits and the license in DATA/HQMUSIC. The player resolves that folder relative to its executable regardless of the launch directory. A missing recording falls back to MIDI when available.

Keep the sample pack private pending publisher clearance. The music archive is optional for building the game.
