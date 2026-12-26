# Runtime design

## Game integration

The game retains its Win32 calling conventions, object sizes and script identifiers. MSVC links the player directly. The [public interface](steam/Overseer.def) keeps the existing export names and ordinals. See [Building.md](Building.md) for the build and tests.

[Host startup](steam/render/host.cpp) selects double precision and runs the game initializers in order before starting a session. The [game adapters](steam/game-abi.h) resolve record identifiers relative to linked storage and look up callback identifiers in a sorted table. These identifiers remain stable when the linker moves functions or Windows rebases the executable. The [game records](steam/data/README.md) hold direct pointers for virtual calls and dispatch. Keep structure changes local to the owning adapter and check sizes and offsets.

Use the [typed UI methods](steam/ui/game-ui.h) for known window and dialog operations. Pass the timer owner, ID and delay in milliseconds in that order. The adapter handles the different argument orders of the underlying methods. Keep dynamic dispatch where the game selects the callback at runtime.

The [window and preference views](steam/render/game-records.h) borrow existing storage. The [board piece layout](steam/game/board-piece.h) is shared by drawing, hit testing and persistence. Preserve packed field offsets when changing these definitions. An extra padding byte would change the stride for every subsequent piece.

## Rendering and interaction

[game.cpp](steam/render/game.cpp) translates room drawing and interface calls into one Direct3D 11 presentation. [gpu.cpp](steam/render/gpu.cpp) owns the device, swap chain, render targets and textures. The system requests hardware rendering and supports WARP for software rendering. Performance-sensitive features depend on device capabilities. The scene's lighting is largely baked into the artwork. Preserve its colors and use filtering and antialiasing to improve edges and texture sampling.

The interface stores premultiplied color and coverage together so the game's save and restore operations preserve translucent pixels. For opacity and tint operations the adapter reads the rasterizer's fixed-point weight and writes coverage alongside the native RGB result. The span writer applies key and depth tests before changing coverage. Skipped pixels keep their original alpha, and black ink remains visible.

Some windows write directly into the canvas. The compositor compares rows with the previous frame, and converts changed rows. Only the reserved transparency key opens a hole in opaque artwork. Caption and narration layers handle their own black mattes and outlines. It retains visible bounds for software rendering and uploads the affected band, including erased pixels. Device recreation and temporary inventory overlays force a full texture refresh.

[maps.h](steam/render/maps.h) decodes indexed images and palettes. Masked textures and sprites compare palette keys at six bits per channel. This preserves the same holes when an animation replaces a full-range MAP palette with its six-bit H2O palette. Matching texels become transparent black before filtering and mip generation. Unmasked materials retain every color. Animated materials can change indices and palette entries together. Refresh the complete texture and regenerate mipmaps after each change. Room changes release the old material cache before registering the new set.

[Presentation](steam/render/compositor/presentation.h) fits authored coordinates to the window once. The same projection positions the canvas, transient sprites and focus outlines. Mouse events, pointer warps and capture use its inverse in client pixels. Render targets smaller than the window receive a scaled copy of the fit. The camera and movie aperture keep their own aspect ratios.

* Puzzle boards use the original 640 by 480 artwork at the origin. Inspection art occupies a centered rectangle of that size in the shared texture. Title art and retained boards use a separate fixed backdrop so a responsive menu can appear above them.
* The interface uses the full logical width at a height of 600. Side panels and their hit zones move together. A paragraph retains the view in which it started so switching pages cannot resize a line during narration.
* A modal page owns its pointer limits. PageScope restores them on exit and temporarily supplies the legacy board controls with the dimensions they read from WinMan. Pixel storage, row pointers and pitch remain stable.
* The renderer covers whole pixel centers and samples from the continuous projected rectangle. This keeps the edge of a cropped animation frame aligned at fractional scales.

[The preferences resource script](steam/preferences.rc) rearranges existing controls and labels. [preferences.inl](steam/render/settings/preferences.inl) separates pending choices from saved settings. OK applies the selection and Cancel discards edits. Monitor changes reset the resolution choice. The aspect ratio takes effect at startup. All options share `%LOCALAPPDATA%\Overseer\Tex.ini`. Presentation holds display and speaker choices. Audio holds the MIDI output name. MIDI retains its original volume and mute controls.

[Settings](steam/settings.h) imports the installationâ€™s Sentry.ini and Tex.ini and the previous per-user Overseer-Presentation.ini when the destination is absent. It publishes a complete UTF-16 profile without replacing an existing one. The clientâ€™s startup probe checks for SYSTEM so a presentation-only profile still gets factory defaults. Default.ini and player saves stay in their original locations.

## Movie playback

[Native playback](steam/render/native/README.md) reads local DVD program streams. A worker decodes video and sound ahead of presentation. Authored field order and repeat flags control reconstruction. The decoder deblocks field rows and grades shadows. The eight notebook JPEGs retain studio levels after JPEG decoding. Their backgrounds average about three luma codes above matching DVD shots. The notebook restores DVD levels and chroma, applying the same shadow curve as playback before the shared display gamma pass. Frames held directly from playback need no second conversion.

The [DVD caption selector](steam/render/session/runtime.inl) uses absolute playback position before compositing each update. It applies the optional DVD delay and original movie multiplier, with reviewed rates for C14.020 and C24.000 (0.91), C11.026 and C06.008 (0.99), and C47.032 (1.287). The restaurant scene C41.000 retains its cue map. C47.032 ends on English cue 57. The five later records describe dialogue outside the DVD edit. The compositor presents the original 580-pixel wrapped text on a centered 640Ã—480 scale, independent of interactive overlays. After a stall it selects the latest due cue. A backward seek resets the forward scan without discarding the loaded text. The dialog timer still checks for skips and completion.

The clock advances at 60 fields per second. Audio resampling follows the same speed adjustment. Buffer sizes include every channel, while timestamps and seeks count sample frames. The last presented picture stays available during a dialogue hold. A room or opaque menu replaces it. Fit movies inside the available screen without cropping. Apply brightness after compositing the complete picture.

## Focus during playback

Windows system commands request an action and may leave the game in the foreground. The window procedure passes task switching and ordinary idle requests to Windows. Application activation handles the corresponding focus changes. This also covers static item examinations and dialogue holds.

During visible foreground playback, the player consumes screen-saver requests and periodically resets the display and system idle timers as pictures advance. It makes no persistent power request. Pause, background playback and the final dialogue frame stop the resets.

## Audio and music

The game supplies mono PCM cues, source positions, orientation, sound radii and listener orientation. The mixer receives complete listener poses and source updates under its output lock. [mixer.cpp](steam/audio/mixer.cpp) resamples and mixes them at 48 kHz. Windows converts the shared stream to the endpoint rate. Stereo uses equal-power panning, a short far-ear delay and rear damping. The room return approximates a small space without requiring geometry data. Nonpositional narration stays dry. Spatial sounds retain their authored inner radius and use 130% of the authored outer radius for attenuation. The smooth fade to silence continues for half the span between the inner and expanded outer radii. Panning and rear filtering retain the authored distances.

The mixer publishes released PCM slots to a bounded queue in playback order. One event wakes the refill worker, which takes the playback lock before claiming a slot and releases the output lock before reading or decoding audio. Loops restart in the free slot while the last packet plays. Finite cues and narration drain before the next cue starts. Cancelling a cue discards outstanding packets without generating refill events.

[The shared audio worker](steam/audio/device.h) owns a single WASAPI render endpoint. Positional cues, movie audio and recorded music feed the same float mix. Narration stays centered, stereo movie sound uses the front pair and six-channel movies retain their speaker assignments on supported systems. The worker downmixes when the endpoint changes to stereo.

IAudioClock supplies the play position. The movie presentation clock interpolates between samples within the submitted frame range. Recorded score markers advance when the corresponding audio blocks retire. IMMNotificationClient signals default output changes. If the endpoint fails or stalls, a monotonic 48 kHz timeline continues rendering into a discard buffer until the worker can reopen the output. This keeps dialogue completion events and script progress independent of device availability. Windows MIDI synthesis remains an external system service.

[music.cpp](steam/midi/music.cpp) schedules the game's HMI score, branches and triggers with a monotonic clock. Device names survive changes in enumeration order. If no saved output matches, the game prefers installed HQ recordings, then Microsoft GS Wavetable Synth if available. The quality of synthesis depends on the selected device.

## Recovery and input

The renderer reacts to device removal outside the window callback. It uploads live textures from CPU images, rebuilds the scene and tries the saved display mode first. Borderless and WARP are fallback choices. Foreground activation checks exclusive status on the next present. Monitor timing comes from the selected active display path, including fractional rates.

Modern mouse look accumulates raw device movement between simulation steps. Pointer interaction continues to use normal window messages. MouseSensitivity is a percentage and InvertY changes the vertical sign. The controls section in Tex.ini is shared across profiles.

C++ adapters catch exceptions at the game boundary and return an error compatible with the original calling convention. The script clock expires a timer on the exact final tick. This can shorten a wait by one 100 ms tick compared with the old strict comparison.

## Scene motion

Room movement uses differences between successive multimedia timer readings, capped at 500 ms. The audio worker requests 1 ms timer resolution. Mouse and wheel pitch use the same Â±90Â° limits as the room camera.

[scene_clock.inl](steam/render/scripts/scene_clock.inl) keeps the requested duration and derives a key index from elapsed time. A boundary check protects exact transitions. Authored nonuniform tracks retain their timestamps. Looping carries elapsed time across complete cycles. One-shot and chained actions keep their destination behavior. Movement remains discrete so script checks stay aligned with the original poses.
