#include "control-state.h"
extern "C" P __fastcall BeginWindowPaint(P, void *, P);

namespace controlPaint {
using raster::Region;

// The scope ends before child painting or animation waits. Nested paints
// must restore clipping, raster state and cursor visibility in reverse order.
class Paint {
    P manager;
public:
    P const canvas;
    explicit Paint(P window) : manager(puzzle::manager()), canvas(BeginWindowPaint(manager, nullptr, window)) {}
    Paint(const Paint &) = delete;
    Paint &operator=(const Paint &) = delete;
    ~Paint() { FinishWindowPaint(manager, nullptr); }
};

// During a blocking animation the artwork stays unchanged. Decode its key
// once, then move a cropped view. The final paint commits the settled image
// for later owner-draw calls and saved backgrounds.
class MovingArt {
    UiSprite art{};
public:
    MovingArt(P image, bool animate, bool keyed = true) noexcept
    {
        if (!animate || !image || !display || display->slidingPanel.pixels) return;
        try {
            art = DragOverlay::sprite(display->panelPixels, 0, 0, image, 0,
                                      at<int>(image, 8), at<int>(image, 12), *game<Pixel *>(0x56721c), keyed);
            if (art.pixels) art.revision = ++display->panelRevision;
        } catch (...) {
            diagnostics::log("Panel texture preparation failed");
        }
    }
    MovingArt(const MovingArt &) = delete;
    void clear() const
    {
        if (display && display->slidingPanel.revision == art.revision && display->slidingPanel.pixels == art.pixels) display->slidingPanel = {};
    }
    ~MovingArt() { clear(); }
    bool show(P canvas, int x, int y, Region source) const
    {
        if (!art.pixels || !display || display->panelRevision != art.revision || display->panelPixels.data() != art.pixels) return false;
        if (source.left < 0 || source.top < 0 || source.right >= int(art.width) ||
            source.bottom >= int(art.height) || source.width() <= 0 || source.height() <= 0) return false;
        x += at<int>(canvas, 0x18);
        y += at<int>(canvas, 0x1c);
        Region dst{x, y, x + source.width() - 1, y + source.height() - 1};
        clear();
        if (!dst.clip(canvas)) return true;
        auto &visible = display->slidingPanel;
        visible = art;
        visible.x = float(dst.left);
        visible.y = float(dst.top);
        visible.source = {float(source.left + dst.left - x), float(source.top + dst.top - y),
                          float(dst.width()), float(dst.height())};
        return true;
    }
};

struct DrawItem {
    P control, canvas;
    Region bounds;
    int message, id, index, flags;
    unsigned data;
};
static_assert(sizeof(DrawItem) == 44);

static ControlState stateOf(P self)
{
    return {(self[0x2c] & 8) != 0, at<P>(puzzle::manager(),8) == self};
}
static void border(P self, P canvas, Region box, bool raised)
{
    views::invoke(raised ? gameEntry::raiseBorder : gameEntry::lowerBorder,self,canvas,box);
}

static unsigned char drawButton(P self, unsigned char action)
{
    int flags = stateOf(self).flags();
    DrawItem item{self, nullptr, at<Region>(self, 0x14), 0x80, at<int>(self, 0x24), 0, flags, action};
    views::dispatch(at<P>(self, 0x30), 0x80, &item);
    return static_cast<unsigned char>(item.data);
}
}
namespace controlPaint {
void pen(P self, P canvas, int offset)
{
    Pixel result{};
    views::dispatch<Pixel *>(canvas, 0x2c, &result, at<unsigned>(self, offset) & 0xffffff);
}

}
