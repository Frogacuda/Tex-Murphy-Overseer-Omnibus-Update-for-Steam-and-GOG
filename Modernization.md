# Engine modernization review

This log tracks decisions and follow-up work in the Steam and GOG code. Sizes below describe the former Win32 blocks in bytes. They help locate substantial ports but do not measure current cost. Entries distinguish source inspection from runtime measurements. The scenes listed are test cases to run before accepting a replacement.

## First pass. Reuse existing presentation and mixer services

### G1. Puzzle overlays and the saved background

**Retain board composition.** The brain pointer and actors now share BoardSprite for synchronous save, keyed draw, restore and repaint. The backing strip can include another sprite. The indicator and meter use the same board, and the actor grid sends its dirty regions to the puzzle before the final paint. Keep RefreshBoardSprites in that order. The [board test](steam/tests/view-logic.cpp) exercises overlap, a keyed hole, a clipped edge and removal using an in-memory canvas. Still check focus and narration in the game.

Review `PaintBrainPointer` (2,454 bytes), `PaintBrainActor` (1,627) in [brain-paint](steam/render/puzzles/brain-paint.inl) and `RefreshBoardSprites` (1,282) in [board-sprites](steam/render/puzzles/board-sprites.inl). Compare their save, restore and draw sequence with [DragOverlay](steam/render/compositor/drag-overlay.inl) and the independent layers in [Display](steam/render/compositor/display.inl). A moving sprite can be submitted with a source rectangle and a hotspot when no later draw samples the changed canvas.

Keep heading selection, hit testing, puzzle state and the order of overlapping sprites on the CPU. Check the brain save A.041 while narration is active and after losing focus. Compare a stationary frame, a moving frame, a clipped edge and the first frame after release. Include the control panel in A.058 to catch trails and opaque key rectangles.

### G2. Control artwork and cached button states

**Shared painter implemented.** [ControlState](steam/render/widgets/control-state.h) supplies owner flags and radio frame selection. Buttons, radio controls, dropdowns and scroll controls share state, borders or arrow drawing where applicable. Focus on a disabled control still has different consequences for a dropdown border and a radio caption. With OVERSEER_RENDER_LOG enabled, count Button art records by control and resource within one window lifetime. Startup alone produced no samples. Defer any extra artwork cache until repeated loads are demonstrated.

**Blits and transforms.** [Canvas spans](steam/render/canvas/canvas-span.inl) use the shared row sampler for normal 32-bit scaled copies, precise keys and palette-indexed art. Flip direction stays in the row traversal. Depth and blend modes retain their own logic. [OrientBoardPiece](steam/render/puzzles/board-pieces.inl) updates the rotated image dimensions and uses them to constrain the piece. Preserve those pixels. Travel icons and inventory thumbnails also feed persistent panel images. Prefer the GPU for display-only cropping and scaling after panel preparation.

`BuildNormalArtwork` (5,347) in [button-artwork](steam/render/widgets/button-artwork.inl) is the largest individual drawing port reviewed. It stretches artwork, sometimes reverses the source rows, then builds a bevel with four sets of blended lines and prepares pressed artwork. First count rebuilds per control. Cache at the source size if it is repeatedly rebuilt. Keep the current CPU result when another control reads its pixels.

`DrawRadioControl` (4,088), `PaintControlArrow` (3,339), `PaintDropdownSelection` (2,691) and `PaintUpArrow` (2,241) in [widgets](steam/render/widgets) are better candidates for shared state drawing. Consolidate focus, disabled and pressed decoration with the existing control painter. Preserve owner-draw dispatch and the original bitmap fonts. Compare the audio diamonds, keyboard toggle, resolution list and held scroll buttons at 4:3 and wide aspect. Check opaque black and both 252 and 255 magenta keys.

### G3. Panel motion, snapshots and presentation cost

**Implemented.** Both slide entry paths share [elapsed motion](steam/render/panels/slide-open.inl). A panel texture revision identifies immutable artwork during motion. D3D11 moves the crop, then the settled image is painted into the canvas. Unversioned sprites still upload on every draw. Preserve modal captures because Show and OnRefresh can restore pixels after a parent redraw.

[CanvasPlane](steam/render/compositor/plane-update.inl) still checks raw rows but converts only changed spans and uploads their bounding rectangle. A coverage change invalidates the plane. In a local D3D11 WARP test with a moving 33 by 32 patch on a 1067 by 600 canvas, the upload fell from 136,576 to 4,224 bytes per update. Readback matched the full conversion. This measures a synthetic workload. The row scan still dominates that test.

[Pane transitions](steam/render/panels/pane-transitions.inl) already share MovingArt and paintSlice. The script specifies travel in 10 ms units. Preserve the final bounds, event order and open/close notifications. Exercise inventory and travel panels from both edges and the top panel at 60 and 120 Hz. Include `PaintTravelIcon` (2,271) and `RefreshInventorySlots` when checking which icons can share a cached layer.

[Window backgrounds](steam/ui/background.inl) still capture pixels for restore-enabled children. Trace Show, OnRefresh and modal teardown before retiring any snapshots. A control may read a snapshot after its parent has repainted. Verify nested drop-downs, closing Load during dialogue, and the final safe frame during narration.

[CanvasPlane::update](steam/render/compositor/canvas-plane.inl) compares rows before conversion and already sends damage bounds to Gpu::compose. Measure row scans and uploads separately on WARP. Explicit invalidation can skip unchanged rows only after accounting for direct pixel writes, palette changes and held frames. Leave a conservative scan for untracked writers.

### A1. Two packet queues and one output voice

Follow [cue playback](steam/game/cue-playback.inl) through [packet submission](steam/audio/packets.inl), [AudioRefill](steam/audio/refill.inl) and [Voice::pop](steam/audio/mixer.cpp). The game starts two packets per cue. The completion worker checks ownership after a wake because a stop and restart can overtake it. A future mixer-owned queue could retire the per-slot event plumbing. Keep archive reads and SQSH expansion off the real-time output callback.

Pause saves the previous packet cursor for room cues. Speech closes the stream instead. Preserve that distinction along with loop count, successor, drain and shutdown behavior. Compare simultaneous speech and ambience, pause/resume mid-packet, skipping twice, room changes, and device switches. Test the 8,228-byte expansion in R03.008. The 8,192-byte legacy clip area is too small to own every decoded packet.

### A2. Emitter and listener adapters

[Channel](steam/audio/channel.inl) and [Engine and Ear](steam/audio/environment.inl) translate game-facing interfaces into the current mixer. [Device calls](steam/game/device-calls.inl) and the fixed-layout cue methods still use those interfaces. Replace a virtual call only once all its callers and release paths have a direct equivalent. Check profile selection, orientation, master gain, narration level, distance falloff and stereo versus 5.1. A shared output does not imply the interface is dead.

## Keep game decisions separate from presentation

### G4. Room projection and draw submission

Profile [ProjectDepthFaces and ProjectFlatFaces](steam/render/world/face-projection.inl) through [Draw](steam/render/world/world-submission.inl) and [Gpu::triangles](steam/render/gpu.cpp). Both projection paths already share emit. Measure vertex conversion and batch uploads before moving transforms to a shader. Check selection at door edges, portal clipping, translucent faces and WARP. Trace Refresh and Replace through animated texture uploads so a cache cannot conceal a changed frame.

Keep [DrawRoomFrame](steam/render/world/room-frame.inl) (3,852 bytes) in charge of pacing, callbacks and picking. [SplitSceneFace](steam/render/world/region-split.inl) (2,775 bytes) and [InitializeRoomResources](steam/render/world/room-data.inl) (2,041 bytes) also belong on the CPU. Face splitting and parsing collision, visibility and geometry data serve purposes beyond drawing.

### G5. Animation frame presentation

[FLIC runs](steam/render/images/flic-runs.inl) and [frame updates](steam/render/images/flic-frames.inl) reconstruct frames from previous pixels. Keep decoding and palette changes together. Investigate presenting the reconstructed frame through the existing compositor when scaling repeats. Compare skipped lines, palette-only updates, partial frames and the last examination frame on both aspect settings.

### G6. Keyed sprite and span coverage

Review [spritePixel](steam/render/canvas/sprite-scan.inl), [span operations](steam/render/canvas/canvas-span.inl) and [canvas copies](steam/render/canvas/canvas-copy.inl) before sharing coverage with the [canvas plane](steam/render/compositor/canvas-plane.inl). Sprite keys compare six significant bits per palette channel. Preserve exact comparisons where the caller requests them. Check near-key pixels, opaque black score panels, the translucent interaction oval, the dragged item hotspot and trails on the control panel knobs. Keep a CPU path for subsequent reads of the same canvas.

### A3. Sound data boundaries

[ReadSceneWaveHeader](steam/game/scene-wave.inl) scans a 256-byte prefix. [Cue preparation](steam/audio/prepare.inl) passes 256 for room sounds. Establish the available byte count from the owning resource before sharing a length-aware reader. Compare short headers, additional RIFF chunks, SQSH packet boundaries, looping and narration completion. The [sound check](steam/tests/sound/check.cpp) recognizes the damaged R31 bank clip by the embedded Floor NE.gif directory entry and skips the remaining packets in that clip. Include that case when testing error recovery.

### A4. Music transitions and dialogue movies

Keep [ApplySongBranch](steam/game/music-control.inl) and the [music service](steam/midi/music.cpp) distinct until both MIDI and recorded cues pass the same branch, pause and resume tests. [PresentSceneMovie](steam/render/media/movie-dialog.inl) (3,198 bytes) coordinates dialogue. Trace [movie controls](steam/render/media/movie-controls.inl) through [native playback](steam/render/native/play.cpp) before removing any duplicated timing work. Verify skip, held dialogue frames, subtitle progression and return from the load menu.

## Adding a target

Record the entry point and caller, the current engine service that could take over, any state read back by the game, and the scenes or tests that distinguish a safe replacement. Mark a candidate as measured only after capturing runtime evidence.
