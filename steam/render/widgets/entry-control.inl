namespace entryControl {
using views::invoke;
using views::dispatch;
using raster::Region;
struct State {
    P canvas;
    int capacity, anchor, caret, visible, length, scroll, reserved, dragging;
};
static State& state(P self) { return at<State>(self, 0x84); }
static int width(P self, int last) { return invoke<int>(0x4d0031, self, last); }

extern "C" void __fastcall PaintEntryField(P self, void *)
{
    auto& field = state(self);
    P canvas = field.canvas;
    P manager = gameAbi::slot(gameSlot::windows);
    Region& clip = at<Region>(canvas, 0x20);
    Region box = clip;
    bool disabled = (self[0x2c] & 8) != 0;
    raster::state(canvas).filled = 1;
    controlPaint::pen(self, canvas, disabled ? 0x6e : 0x50);
    invoke(gameEntry::drawCanvasRectangle, canvas, box);
    invoke(gameView::windows(manager).focus == self ? gameEntry::raiseBorder : gameEntry::lowerBorder, self, canvas, box);
    Region inner{box.left+1, box.top+1, box.right-1, box.bottom-1};
    clip = intersectInclusive(inner, at<Region>(canvas, 0x30));
    if (field.anchor != field.caret) {
        int start = width(self, std::min(field.anchor, field.caret)) - field.scroll + 3;
        int end = width(self, std::max(field.anchor, field.caret)) - field.scroll + 3;
        controlPaint::pen(self, canvas, 0x71);
        invoke(gameEntry::drawCanvasRectangle, canvas, start, inner.top+1, end, inner.bottom-1);
    }
    controlPaint::position(canvas, 4 - field.scroll, 2);
    P font = raster::state(gameView::windows(manager).screen).smoothFont;
    controlPaint::pen(self, canvas, disabled ? 0x6b : 0x5c);
    invoke(0x4b5989, font, canvas, dispatch<P>(self, 0xcc), 0);
    clip = intersectInclusive(box, at<Region>(canvas, 0x30));
}

extern "C" P __fastcall CreateEntryField(P self, void *, int x, int y, int w, int ignoredHeight,
                                         P parent, int style, unsigned flags)
{
    (void)ignoredHeight;
    at<Region>(self, 0x14) = {};
    at<P>(self, 0) = game<P>(0x52a000);
    at<int>(self, 12) = 0;
    invoke(0x4bec1f, self, x, y, w, dropdown::lineHeight(), parent, style, flags);
    at<P>(self, 0) = game<P>(0x52e608);
    auto& field = state(self);
    field = {};
    field.capacity = 256;
    Region box = at<Region>(self, 0x14);
    P screen = gameView::windows().screen;
    field.canvas = dispatch<P>(screen, 0x1c, std::abs(box.right-box.left)+1, std::abs(box.bottom-box.top)+1);
    P text = views::allocate(field.capacity + 1);
    *text = 0;
    invoke(0x4c0c61, self, text, 1);
    PaintEntryField(self, nullptr);
    return self;
}

extern "C" void __fastcall DrawEntryCaret(P self, void *)
{
    auto& field = state(self);
    if (field.anchor != field.caret) return;
    P manager = gameAbi::slot(gameSlot::windows);
    P canvas = invoke<P>(gameEntry::beginWindowPaint, manager, self);
    raster::state(canvas).ink = *game<unsigned *>(0x594058);
    Region box = at<Region>(self, 0x14);
    int x = box.left + width(self, field.anchor) - field.scroll + 4;
    for (int i = 0; i < 2; ++i) {
        controlPaint::position(canvas, x-i, box.top+2);
        invoke(gameEntry::canvasLineTo, canvas, x-i, box.bottom-2);
    }
    invoke(gameEntry::finishWindowPaint, manager);
    field.visible = 1;
}

static void refresh(P self, bool notify, bool drawCaret)
{
    if (notify) dispatch(at<P>(self, 0x30), 0x18, self, 601);
    PaintEntryField(self, nullptr);
    dispatch(self, 0xb4);
    if (notify) dispatch(at<P>(self, 0x30), 0x18, self, 600);
    if (drawCaret) DrawEntryCaret(self, nullptr);
}

extern "C" void __fastcall DragEntrySelection(P self, void *, int x, int)
{
    auto& field = state(self);
    if (!field.dragging) return;
    Region box = at<Region>(self, 0x14);
    if (x < box.left + 4) {
        field.scroll = std::max(0, field.scroll - 16);
        x = box.left + 4;
    } else if (x > box.right - 4) {
        int limit = std::max(0, width(self, field.length) - box.width() + 8);
        field.scroll = std::min(limit, field.scroll + 16);
        x = box.right - 4;
    }
    field.caret = invoke<int>(0x4d0207, self, x - box.left - 4 + field.scroll);
    refresh(self, false, true);
}

extern "C" void __fastcall InsertEntryCharacter(P self, void *, int key)
{
    unsigned flags = self[0x2e];
    if (flags & 32) return;
    if (key < 32 || key > 255) {
        dispatch(at<P>(self, 0x30), 0x30, key);
        return;
    }
    if (key == ' ') {
        if (flags & 64) return;
    } else {
        auto first = game<int(__cdecl *)(int)>(0x5190b0);
        auto second = game<int(__cdecl *)(int)>(0x519070);
        if (flags & 4) { if (!first(key)) return; }
        else if (flags & 2) { if (!second(key)) return; }
        else if ((flags & 8) && !second(key) && !first(key)) return;
    }
    auto& field = state(self);
    P text = dispatch<P>(self, 0xcc);
    invoke<int>(0x4cfc62, self);
    if (field.length >= field.capacity) return;
    if (field.anchor < field.length)
        std::memmove(text+field.anchor+1, text+field.anchor, field.length-field.anchor);
    text[field.anchor++] = static_cast<unsigned char>(key);
    field.caret = field.anchor;
    text[++field.length] = 0;
    dispatch(at<P>(self, 0x30), 0x18, self, 601);
    invoke(0x4d00bf, self);
    refresh(self, false, false);
    dispatch(at<P>(self, 0x30), 0x18, self, 600);
}

extern "C" void __fastcall HandleEntryKey(P self, void *, int key)
{
    auto& field = state(self);
    switch (key) {
    case VK_HOME: case VK_END: case VK_LEFT: case VK_RIGHT: {
        bool extend = GetAsyncKeyState(VK_SHIFT) < 0;
        if (key == VK_HOME) field.caret = field.scroll = 0;
        else if (key == VK_END) field.caret = field.length;
        else if (!extend && field.anchor != field.caret)
            field.caret = key == VK_LEFT ? std::min(field.anchor, field.caret) : std::max(field.anchor, field.caret);
        else if (key == VK_LEFT) field.caret = std::max(0, field.caret - 1);
        else field.caret = std::min(field.length, field.caret + 1);
        if (!extend) field.anchor = field.caret;
        break;
    }
    case VK_DELETE: case VK_BACK:
        if (!invoke<int>(0x4cfc62, self))
            invoke(0x4cfd62, self, field.anchor + (key == VK_DELETE));
        if (key == VK_BACK) invoke(0x4d016e, self);
        break;
    default:
        dispatch(at<P>(self, 0x30), 0x28, key);
        return;
    }
    if (key != VK_HOME) invoke(0x4d00bf, self);
    refresh(self, key != VK_LEFT && key != VK_RIGHT, true);
}
}
