#include "settings/profile-value.h"
// Steam build 478885. Adapter for the game's DDVideo and rasterizer methods.
#include "gpu.h"
#include "images/gif-image.h"
#include "images/jpeg-color.h"
#include "images/jpeg-scan.h"
#include "images/jpeg-transform.h"
#include "images/animation-blocks.inl"
#include "movie.h"
#include "../diagnostics.h"

#include <cmath>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <memory>
#include <windowsx.h>
#include <mmsystem.h>
#include "../midi/devices.h"
#include "../audio/layout.h"
#include <functional>
using namespace native;
static_assert(sizeof(void *) == 4);
namespace
{
using P = unsigned char *;
template <class T> T &at(void *p, unsigned offset)
{
    return *reinterpret_cast<T *>(static_cast<P>(p) + offset);
}
template <class T> T game(unsigned address)
{
    return reinterpret_cast<T>(reinterpret_cast<P>(GetModuleHandleW(nullptr)) + address - 0x400000);
}
void report(const char *fmt, ...)
{
    char file[MAX_PATH];
    auto n = GetEnvironmentVariableA("OVERSEER_RENDER_LOG", file, MAX_PATH);
    if (!n || n >= MAX_PATH)
        return;
    FILE *f = nullptr;
    if (fopen_s(&f, file, "a"))
        return;
    va_list args;
    va_start(args, fmt);
    vfprintf(f, fmt, args);
    va_end(args);
    fputc('\n', f);
    fclose(f);
}
constexpr Pixel transparent = 0x00111012;
#include "media/movie-wake.inl"
#include "compositor/coverage.inl"
#include "compositor/canvas-plane.inl"
#include "compositor/drag-overlay.inl"
#include "input/pacing.inl"
#include "compositor/text-layers.inl"
#include "compositor/display.inl"
#include "input/window_clock.inl"
#include "input/window-messages.inl"
#include "resources/map-reader.inl"
} // namespace

#define METHOD extern "C" int __fastcall

#include "session/scene-save.inl"
#include "media/installed-media.inl"
#include "settings/profile-paths.inl"
#include "settings/profile-io.inl"

#include "settings/preferences.inl"
#include "input/controls.inl"
#include "input/gameplay-pump.inl"
#include "canvas/sprite-scan.inl"
#include "compositor/overlay-hooks.inl"
#include "input/walk-and-pitch.inl"
#include "compositor/backdrops.inl"
#include "puzzles/puzzle-layout.inl"
#include "compositor/modal-layers.inl"
#include "canvas/canvas-surfaces.inl"
#include "panels/panel-clock.inl"
#include "compositor/drag-position.inl"
#include "compositor/primary-surface.inl"
#include "input/cursor-bounds.inl"
#include "world/renderer-init.inl"
#include "world/world-submission.inl"
#include "media/movie-controls.inl"
#include "resources/archives.inl"
#include "compositor/speech-layers.inl"
OV_FAILURE_VOID
#include "puzzles/instruction-clock.inl"
#include "puzzles/brain-motion.inl"
#include "scripts/scene_clock.inl"

#include "../ui/launch-dialog.inl"

#include "../ui/surface-init.inl"

#include "../ui/finish-views.inl"

#include "images/gif-loader.inl"

#include "images/jpeg-loader.inl"

#include "world/pose.inl"

#include "scripts/view-actions.inl"

#include "world/view-construction.inl"

#include "puzzles/puzzle-resources.inl"

#include "session/session-actions.inl"

#include "world/mesh-edges.inl"

#include "session/game-heap.inl"

#include "dialogs/dialog-actions.inl"

#include "puzzles/puzzle-playback.inl"

#include "panels/room-panels.inl"

#include "scripts/script-panels.inl"

#include "dialogs/selection-dialogs.inl"

#include "puzzles/puzzle-construction.inl"

#include "puzzles/board-labels.inl"

#include "puzzles/circuit-panel.inl"

#include "world/scene-maps.inl"
#include "resources/archive-reader.inl"

#include "canvas/canvas-raster.inl"

#include "canvas/canvas-storage.inl"

#include "widgets/bitmap-labels.inl"

#include "canvas/canvas-lines.inl"

#include "canvas/canvas-copy.inl"
#include "widgets/control-paint.inl"

#include "widgets/control-events.inl"

#include "widgets/button-input.inl"

#include "session/saved-profiles.inl"

#include "session/load-profile.inl"

#include "session/save-list.inl"

#include "puzzles/magnetic-key.inl"

#include "session/delete-save.inl"

#include "images/flic-frames.inl"

#include "images/flic-storage.inl"

#include "canvas/canvas-overlay.inl"

#include "panels/action-icons.inl"

#include "panels/action-grid.inl"

#include "widgets/strip-buttons.inl"

#include "scripts/scene-progress.inl"

#include "session/new-player.inl"

#include "puzzles/puzzle-keypads.inl"

#include "world/view-motion.inl"
#include "panels/navigation-panel.inl"

#include "media/video-chapters.inl"

#include "conversation/choice-panel.inl"

#include "conversation/choice-notes.inl"

#include "conversation/choice-animation.inl"

#include "settings/binding-events.inl"

#include "settings/binding-layout.inl"

#include "dialogs/dialog-focus.inl"

#include "scripts/sound-dialog.inl"

#include "scripts/score-startup.inl"

#include "scripts/room-score.inl"

#include "input/sequence-input.inl"

#include "puzzles/brain-events.inl"

#include "puzzles/brain-board.inl"

#include "puzzles/pattern-layout.inl"

#include "puzzles/pattern-labels.inl"

#include "panels/panel-commands.inl"

#include "media/panel-movies.inl"

#include "panels/folding-pane.inl"

#include "input/side-hover.inl"

#include "panels/dock-layout.inl"

#include "inventory/clue-display.inl"

#include "panels/slide-open.inl"

#include "panels/dock-paint.inl"

#include "panels/top-panel.inl"

#include "panels/travel-view.inl"

#include "resources/help-resources.inl"

#include "inventory/history-view.inl"

#include "canvas/canvas-clipping.inl"

#include "scripts/script-captions.inl"

#include "media/media-lookups.inl"

#include "puzzles/board-selections.inl"

#include "world/camera-motion.inl"

#include "world/camera-planes.inl"

#include "world/project-and-slide.inl"

#include "input/sweep-motion.inl"

#include "input/height-path.inl"

#include "world/visible-faces.inl"

#include "world/polygon-clipping.inl"

#include "widgets/horizontal-scroll.inl"


#include "widgets/scroll-paint.inl"

#include "dialogs/message-dialog.inl"

#include "widgets/list-control.inl"

#include "widgets/list-rows.inl"

#include "widgets/list-input.inl"

#include "widgets/list-paint.inl"

#include "widgets/vertical-scroll.inl"

#include "widgets/vertical-art.inl"

#include "images/picture-files.inl"

#include "resources/font-cache.inl"

#include "widgets/radio-input.inl"

#include "widgets/checkbox-paint.inl"

#include "canvas/canvas-gradient.inl"

#include "widgets/dropdown.inl"

#include "widgets/label-paint.inl"

#include "input/pointer-view.inl"

#include "input/pointer-hide.inl"

#include "dialogs/dialog-loop.inl"

#include "dialogs/window-service.inl"

#include "widgets/entry-control.inl"

#include "widgets/button-artwork.inl"
#include "widgets/aa-text.inl"
#include "dialogs/dialog-panel.inl"
#include "widgets/owner-text.inl"
#include "puzzles/gear-layout.inl"
#include "panels/panel-refresh.inl"
#include "inventory/inventory-pane.inl"
#include "widgets/button-paint.inl"
#include "widgets/button-tip.inl"

#include "widgets/button-animation.inl"

#include "panels/panel-artwork.inl"
#include "inventory/menu-examination.inl"
#include "puzzles/board-pieces.inl"
#include "scripts/scene-events.inl"
#include "dialogs/help-events.inl"
#include "puzzles/puzzle-artwork.inl"
#include "dialogs/selector-events.inl"
#include "session/slot-files.inl"
#include "resources/item-resources.inl"
#include "puzzles/puzzle-rules.inl"
#include "images/gallery-palette.inl"
#include "world/actor-grid.inl"
#include "session/board-and-save.inl"
#include "media/clip-and-path.inl"
#include "session/chapter-setup.inl"
#include "scripts/point-scripts.inl"
#include "inventory/page-setup.inl"
#include "inventory/drag-pages.inl"
#include "puzzles/puzzle-inputs.inl"
#include "panels/travel-actions.inl"
#include "input/slot-and-wheel.inl"
#include "puzzles/tile-rules.inl"
#include "puzzles/chess-moves.inl"
#include "widgets/owner-rows.inl"
#include "puzzles/puzzle-meters.inl"
#include "dialogs/window-lifecycle.inl"

#include "resources/dialog-resources.inl"
#include "scripts/scene-playback.inl"
#include "media/movie-dialog.inl"
#include "world/view-services.inl"
#include "panels/panel-services.inl"
#include "input/captured-input.inl"
#include "world/scene-files.inl"
#include "world/scene-resources.inl"
#include "world/face-projection.inl"
#include "world/scene-regions.inl"
#include "world/region-split.inl"
#include "scripts/voice-captions.inl"
#include "panels/turn-panel.inl"
#include "world/device-ranking.inl"
#include "widgets/control-placement.inl"
#include "session/game-state.inl"
#include "dialogs/game-messages.inl"
#include "puzzles/mark-panel.inl"
#include "world/scene-textures.inl"
#include "world/room-loading.inl"
#include "inventory/item-examination.inl"
#include "media/movie-caption-selection.inl"
#include "inventory/clue-pages.inl"
#include "puzzles/domino-board.inl"
#include "puzzles/brain-paint.inl"
#include "puzzles/puzzle-frames.inl"
#include "panels/panel-assembly.inl"
#include "conversation/choice-and-drag.inl"
#include "puzzles/keypad-entry.inl"
#include "scripts/script-playback.inl"
#include "panels/panel-ticks.inl"
#include "inventory/page-answer.inl"
#include "inventory/page-paint.inl"
#include "inventory/note-layout.inl"
#include "scripts/room-script.inl"
#include "world/camera-step.inl"
#include "world/room-frame.inl"
#include "puzzles/board-sprites.inl"
#include "settings/binding-paint.inl"
#include "input/view-input-dispatch.inl"
#include "panels/pane-transitions.inl"
#include "puzzles/piece-board-setup.inl"
#include "panels/travel-panel.inl"
#include "settings/game-options.inl"
#include "panels/panel-marks.inl"
#include "session/play-scene.inl"
#include "widgets/control-arrow.inl"
#include "session/game-services.inl"
#include "session/game-startup.inl"
