extern "C" {
    extern int (__stdcall* getQueued)(QueuedMessage*, unsigned, unsigned, unsigned);
    extern int (__stdcall* translateQueued)(QueuedMessage*);
    extern int (__stdcall* dispatchQueued)(QueuedMessage*);
    int dispatchSingle();
    extern unsigned long windowColors[12];
}

extern "C" int pumpOnce()
{
    QueuedMessage message;
    int available = peekInput(&message, 0, 0, 0, 0);
    if (!available) return 0;
    if (!getQueued(&message, 0, 0, 0)) return message.parameter;
    translateQueued(&message);
    dispatchQueued(&message);
    return available;
}

extern "C" int pumpFiltered()
{
    QueuedMessage message;
    while (peekInput(&message, 0, 0, 0, 0)) {
        if (!getQueued(&message, 0, 0, 0)) return message.parameter;
        if (filterInput(&message.header) == 0x8000) {
            translateQueued(&message);
            dispatchQueued(&message);
        }
    }
    return 0;
}

int WinMan::Dispatch()
{
    if (monkey) simulate();
    if (quit || userExitKey) return 1;
    while (dispatchSingle()) {}
    return 0;
}

// Construct the existing window layout without emitting a second vtable.
struct WindowSeed {
    unsigned char* table;
    unsigned long state[8];
    int id;
    char* text;
    unsigned style;
    unsigned long links[8];
    unsigned long colors[12];
    int alt;
    void* initialize(Window*, int, unsigned);
    void* defaults();
    __forceinline void begin()
    {
        table = baseWindowTable;
        state[2] = 0; // no saved background
        __stosd(state + 4, 0, 4);
    }
    void* createText(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned);
    void* centerText(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned);
    void* fillText(unsigned, unsigned, unsigned, unsigned);
    void* create(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned);
    void* center(unsigned, unsigned, unsigned, unsigned, unsigned);
    void place(int, int, int, int, Window*, int, unsigned long);
    void shutdown();
    void close();
};
static_assert(sizeof(WindowSeed) == 0x84);

void* WindowSeed::initialize(Window* parent, int controlId, unsigned flags)
{
    table = baseWindowTable;
    __stosd(state, 0, 8);
    id = controlId;
    text = nullptr;
    style = flags;
    __stosd(links, 0, 8);
    __movsd(colors, windowColors, 12);
    reinterpret_cast<Window*>(this)->SetParent(parent);
    alt = 0;
    return this;
}

void* WindowSeed::defaults() { return initialize(nullptr, -1, 0); }

void* WindowSeed::createText(unsigned caption, unsigned x, unsigned y, unsigned w, unsigned h,
                             unsigned parent, unsigned control, unsigned flags)
{
    begin();
    reinterpret_cast<ViewBase*>(this)->window(caption, x, y, w, h, parent, control, flags);
    return this;
}

void* WindowSeed::centerText(unsigned caption, unsigned w, unsigned h, unsigned parent,
                             unsigned control, unsigned flags)
{
    begin();
    reinterpret_cast<ViewBase*>(this)->window(caption, -1, -1, w, h, parent, control, flags);
    return this;
}

void* WindowSeed::fillText(unsigned caption, unsigned parent, unsigned control, unsigned flags)
{
    begin();
    reinterpret_cast<ViewBase*>(this)->window(caption, 0, 0, -1, -1, parent, control, flags);
    return this;
}

void* WindowSeed::create(unsigned x, unsigned y, unsigned w, unsigned h, unsigned parent,
                         unsigned control, unsigned flags)
{
    begin();
    reinterpret_cast<TextWindow*>(this)->open(x, y, w, h, reinterpret_cast<Window*>(parent), control, flags);
    return this;
}

void* WindowSeed::center(unsigned w, unsigned h, unsigned parent, unsigned control, unsigned flags)
{
    begin();
    reinterpret_cast<TextWindow*>(this)->open(-1, -1, w, h, reinterpret_cast<Window*>(parent), control, flags);
    return this;
}

void WindowSeed::shutdown()
{
    table = baseWindowTable;
    close();
    if (text) releaseStorage(text);
    text = nullptr;
}

void WindowSeed::place(int x, int y, int w, int h, Window* parent, int control, unsigned long flags)
{
    struct ScreenSize { unsigned reserved[2]; int width, height; };
    auto* screen = reinterpret_cast<ScreenSize*>(windowManager->Screen());
    state[3] = 0;
    text = nullptr;
    __stosd(links, 0, 8);
    id = control;
    style = flags;
    __movsd(colors, windowColors, 12);
    if (h == -1) h = screen->height;
    if (w == -1) w = screen->width;
    if (x == -1) x = (screen->width - w) / 2;
    if (y == -1) y = (screen->height - h) / 2;
    state[4] = x;
    state[5] = y;
    state[6] = unsigned(x) + w - 1;
    state[7] = unsigned(y) + h - 1;
    state[0] = 0;
    alt = 0;
    auto* window = reinterpret_cast<Window*>(this);
    window->SetParent(parent ? parent : windowManager->Root());
    window->AppendChild(window);
}
