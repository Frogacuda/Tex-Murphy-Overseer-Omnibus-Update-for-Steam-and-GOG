#pragma once
#include "canvas-record.h"
#include <initializer_list>

namespace raster {
// WinMan owns its screen. Route painting to a smaller view of the same
// rows without changing the owner's clip, dimensions or drawing state.
class CanvasView {
    using Record = unsigned char *;
    CanvasRecord view{};
    Record original = nullptr;
    Record *slot = nullptr;
public:
    CanvasView() = default;
    CanvasView(const CanvasView &) = delete;
    bool attach(Record &screen, int width, int height) {
        if (slot || !screen || width <= 0 || height <= 0) return false;
        const auto &source = state(screen);
        if (width > source.width || height > source.height) return false;
        view = source;
        view.borrowed |= 15u; // pixels, rows, palette and lock
        view.width = width;
        view.height = height;
        view.originX = view.originY = 0;
        for (auto rect : {view.clip, view.bounds}) {
            rect[0] = rect[1] = 0;
            rect[2] = width - 1;
            rect[3] = height - 1;
        }
        slot = &screen;
        original = screen;
        screen = reinterpret_cast<Record>(&view);
        return true;
    }
    bool active(Record &screen) const {
        return slot == &screen && screen == reinterpret_cast<const unsigned char *>(&view);
    }
    void detach(Record &screen) {
        if (slot != &screen) return;
        if (active(screen)) screen = original;
        slot = nullptr;
        original = nullptr;
    }
};
}
