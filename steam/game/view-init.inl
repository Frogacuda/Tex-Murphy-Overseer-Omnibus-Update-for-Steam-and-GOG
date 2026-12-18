#include "view-base.h"

extern "C" {
    extern unsigned currentChoice;
    extern unsigned char baseWindowTable[];
    extern unsigned char staticTextTable[];
    extern unsigned char frameTable[];
    extern unsigned char imageButtonTable[];
    extern unsigned char imageLabel[];
}

// The base initializer is the only call. The remaining stores set up
// the original packed object and dispatch table.
#pragma pack(push, 1)

struct ChoiceView : ViewBase {
    char gap[0x101-4]; unsigned choice;
    void* initialize(unsigned);
};

void* ChoiceView::initialize(unsigned)
{
    dialog(1035, 0, 0);
    table = tableDialog41F518;
    choice = currentChoice;
    return this;
}

struct PanelZeroView : ViewBase {
    void* initialize();
};

void* PanelZeroView::initialize()
{
    scene(0);
    table = tableScenePanel447BC1;
    return this;
}

struct TextPromptView : ViewBase {
    char gap[0x101-4], prompt[128]; unsigned mode;
    void* initialize(unsigned text, unsigned style);
};

void* TextPromptView::initialize(unsigned text, unsigned style)
{
    dialog(1048, 0, 0);
    table = tableDialog45C317;
    auto source = reinterpret_cast<const char*>(text);
    char* output = prompt;
    while ((*output++ = *source++) != 0) {}
    mode = style;
    return this;
}

struct StripButtonView : ViewBase {
    void* initialize(unsigned owner, unsigned x, unsigned y, unsigned width, unsigned height, unsigned id, unsigned flags);
};

void* StripButtonView::initialize(unsigned owner, unsigned x, unsigned y, unsigned width, unsigned height, unsigned id, unsigned flags)
{
    strip(owner, x, y, width, height, id, flags);
    table = tablePanel483E05468F6A;
    return this;
}

struct PanelEightView : ViewBase {
    char gap[0x152b-4]; int first, count, last;
    void* initialize();
};

void* PanelEightView::initialize()
{
    scene(8);
    table = tableScenePanel46E448;
    first = last = -1;
    count = 0;
    return this;
}

struct PatternView : ViewBase {
    char gap[0x4db-4]; unsigned rows[4]; int selected;
    void* initialize(unsigned id);
};

void* PatternView::initialize(unsigned id)
{
    pattern(id);
    table = tablePatternScreen4788EC;
    for (auto& row : rows) row = 0xfefefefe;
    selected = -1;
    return this;
}

struct DialView : ViewBase {
    char gap[0x196-4];
    int font;
    char gap19a[0x4db-0x19a];
    unsigned history[6];
    unsigned char end;
    int position, steps, tick, start, direction, base;
    unsigned dial;
    int selected, radius, angle;
    void* owner;
    void* initialize(unsigned number, unsigned id);
};

void* DialView::initialize(unsigned number, unsigned id)
{
    pattern(id);
    table = tablePatternScreen47A684;
    dial = number;
    owner = this;
    position = 0;
    for (auto& entry : history) entry = 0;
    end = 0;
    if (dial == 0) { start = 0; steps = 10; }
    if (dial == 1) { start = 5; steps = 9; }
    tick = direction = 0;
    base = 10;
    selected = -1;
    radius = 32;
    angle = 45;
    windowManager->Screen()->reserved5c[2] = font;
    return this;
}

struct VariantView : ViewBase {
    char gap[0x120b-4]; unsigned selected;
    void* initialize(unsigned variant);
};

void* VariantView::initialize(unsigned variant)
{
    scene(variant ? 5 : 3);
    table = tableScenePanel47B33A;
    selected = variant;
    return this;
}

struct PanelElevenView : ViewBase {
    void* initialize();
};

void* PanelElevenView::initialize()
{
    scene(11);
    table = tableScenePanel48D2C1;
    return this;
}

struct CrossView : ViewBase {
    char gap[0x120b-4]; unsigned char rows[8];
    void* initialize();
};

void* CrossView::initialize()
{
    scene(6);
    table = tableScenePanel490931;
    // One bit per cell, both diagonals of the 8x8 board.
    for (int i = 0; i < 8; ++i)
        rows[i] = static_cast<unsigned char>((1 << i) | (128 >> i));
    return this;
}

struct ImageButtonView : ViewBase {
    char gap[0x50-4];
    unsigned char red, green, blue;
    char gap53[0x107-0x53];
    unsigned images[7];
    int selected;
    unsigned char pressed;
    void* initialize(unsigned x, unsigned y, unsigned width, unsigned height, unsigned parent);
};

void* ImageButtonView::initialize(unsigned x, unsigned y, unsigned width, unsigned height, unsigned parent)
{
    button(reinterpret_cast<unsigned>(imageLabel), x, y, width, height, parent,
           ~0u, 0x280, 0, 0, 0, 0, 0, 0, 0, 0);
    table = imageButtonTable;
    for (auto& image : images) image = 0;
    selected = -1;
    pressed = 0;
    red = green = blue = 0;
    return this;
}

struct StaticTextView : ViewBase {
    unsigned gap[2], restore, reserved, bounds[4]; char gap24[0x60]; int enabled;
    void* initialize(unsigned text, unsigned x, unsigned y, unsigned width, unsigned height, unsigned parent, unsigned id, unsigned flags);
};

void* StaticTextView::initialize(unsigned text, unsigned x, unsigned y, unsigned width, unsigned height, unsigned parent, unsigned id, unsigned flags)
{
    bounds[0] = bounds[1] = bounds[2] = bounds[3] = 0;
    table = baseWindowTable;
    restore = 0;
    window(text, x, y, width, height, parent, id, flags);
    table = staticTextTable;
    enabled = 1;
    return this;
}

struct FrameView : ViewBase {
    unsigned gap[2], restore, reserved, bounds[4];
    void* initialize(unsigned text, unsigned x, unsigned y, unsigned width, unsigned height, unsigned parent, unsigned id, unsigned flags);
};

void* FrameView::initialize(unsigned text, unsigned x, unsigned y, unsigned width, unsigned height, unsigned parent, unsigned id, unsigned flags)
{
    bounds[0] = bounds[1] = bounds[2] = bounds[3] = 0;
    table = baseWindowTable;
    restore = 0;
    window(text, x, y, width, height, parent, id, flags);
    table = frameTable;
    return this;
}
#pragma pack(pop)
