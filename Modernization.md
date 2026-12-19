# Engine modernization review

This is a running list of possible follow-up changes. Phase 2 keeps the current behavior. Each entry needs a live caller, an identified output and a comparison case before replacement. File paths in the graphics entries are relative to `steam/render`.

## First candidates

* **G1. Canvas spans and sprite coverage.** Follow `canvas/canvas-copy.inl` through `canvas/sprite-scan.inl` and `canvas/canvas-span.inl`. Separate final overlay draws from writes read back by game logic. Compare both magenta keys, opaque black, indexed sprites and half-pixel scaling before moving any draw to the GPU.
* **A1. Cue scheduling.** Follow room and speech preparation through the two packet slots in `steam/audio/packets.inl` and the completion worker in `steam/audio/refill.inl`. Preserve loop, successor and drain behavior, especially the case where a voice restarts before its old notification is processed.
