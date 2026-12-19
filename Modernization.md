# Engine modernization review

Phase 2 preserves behavior. This log tracks follow-up work in the Steam and GOG code. Sizes below describe the former Win32 blocks in bytes. They help locate substantial ports but do not measure current cost. Evidence here comes from source and dispatch inspection. The scenes listed are test cases to run before accepting a replacement.

## First pass. Reuse existing presentation and mixer services

### G1. Puzzle overlays and the saved background

Start with `PaintBrainPointer` (2,454 bytes), `PaintBrainActor` (1,627) in [brain-paint](steam/render/puzzles/brain-paint.inl) and `RefreshBoardSprites` (1,282) in [board-sprites](steam/render/puzzles/board-sprites.inl). Compare their save, restore and draw sequence with [DragOverlay](steam/render/compositor/drag-overlay.inl) and the independent layers in [Display](steam/render/compositor/display.inl). A moving sprite can be submitted with a source rectangle and a hotspot when no later draw samples the changed canvas.

Keep heading selection, hit testing, puzzle state and the order of overlapping sprites on the CPU. Check the brain save A.041 while narration is active and after losing focus. Compare a stationary frame, a moving frame, a clipped edge and the first frame after release. Include the control panel in A.058 to catch trails and opaque key rectangles.

### G2. Control artwork and cached button states

`BuildNormalArtwork` (5,347) in [button-artwork](steam/render/widgets/button-artwork.inl) is the largest individual drawing port reviewed. It stretches artwork, sometimes reverses the source rows, then builds a bevel with four sets of blended lines and prepares pressed artwork. First count rebuilds per control. Cache at the source size if it is repeatedly rebuilt. Keep the current CPU result when another control reads its pixels.

`DrawRadioControl` (4,088), `PaintControlArrow` (3,339), `PaintDropdownSelection` (2,691) and `PaintUpArrow` (2,241) in [widgets](steam/render/widgets) are better candidates for shared state drawing. Consolidate focus, disabled and pressed decoration with the existing control painter. Preserve owner-draw dispatch and the original bitmap fonts. Compare the audio diamonds, keyboard toggle, resolution list and held scroll buttons at 4:3 and wide aspect. Check opaque black and both 252 and 255 magenta keys.

### G3. Panel motion, snapshots and presentation cost

[Pane transitions](steam/render/panels/pane-transitions.inl) already share MovingArt and paintSlice. The slide loop still repaints slices on 10 ms deadlines. Consider drawing one clipped layer per present using elapsed time. Preserve the final bounds, event order and open/close notifications. Exercise inventory and travel panels from both edges and the top panel at 60 and 120 Hz. Include `PaintTravelIcon` (2,271) and `RefreshInventorySlots` when checking which icons can share a cached layer.

[Window backgrounds](steam/ui/background.inl) still capture pixels for restore-enabled children. Trace Show, OnRefresh and modal teardown before retiring any snapshots. A control may read a snapshot after its parent has repainted. Verify nested drop-downs, closing Load during dialogue, and the final safe frame during narration.

[CanvasPlane::update](steam/render/compositor/canvas-plane.inl) compares rows before conversion and already sends damage bounds to Gpu::compose. Measure row scans and uploads separately on WARP. Explicit invalidation can skip unchanged rows only after accounting for direct pixel writes, palette changes and held frames. Leave a conservative scan for untracked writers.

### A1. Two packet queues and one output voice

Follow [cue playback](steam/game/cue-playback.inl) through [packet submission](steam/audio/packets.inl), [AudioRefill](steam/audio/refill.inl) and [Voice::pop](steam/audio/mixer.cpp). The game starts two packets per cue. The completion worker checks ownership after a wake because a stop and restart can overtake it. A future mixer-owned queue could retire the per-slot event plumbing. Keep archive reads and SQSH expansion off the real-time output callback.

Pause saves the previous packet cursor for room cues. Speech closes the stream instead. Preserve that distinction along with loop count, successor, drain and shutdown behavior. Compare simultaneous speech and ambience, pause/resume mid-packet, skipping twice, room changes, and device switches. Test the 8,228-byte expansion in R03.008. The 8,192-byte legacy clip area is too small to own every decoded packet.

### A2. Emitter and listener adapters

[Channel](steam/audio/channel.inl) and [Engine and Ear](steam/audio/environment.inl) translate game-facing interfaces into the current mixer. [Device calls](steam/game/device-calls.inl) and the fixed-layout cue methods still use those interfaces. Replace a virtual call only once all its callers and release paths have a direct equivalent. Check profile selection, orientation, master gain, narration level, distance falloff and stereo versus 5.1. A shared output does not imply the interface is dead.
