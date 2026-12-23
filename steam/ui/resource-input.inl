extern "C" {
    extern void* (__stdcall* loadModule)(char*);
    extern int (__stdcall* loadString)(void*, int, char*, int);
    extern unsigned (__stdcall* resourceSize)(void*, void*);
    extern char badString[], tgaClass[];
    extern int (__stdcall* systemMetric)(int);
    extern short (__stdcall* keyState)(int);
    extern unsigned (__stdcall* inputTicks)();
    int processTracked(QueuedMessage*);
}

Resource32::Resource32(char* path) : status(0), stringIndex(0)
{
    __stosd(strings, 0, 16);
    for (int i = 0; i < 8; ++i) {
        fonts[i] = nullptr;
        aaFonts[i] = nullptr;
        fontUsers[i] = aaFontUsers[i] = 0;
    }
    module = loadModule(path);
    borrowedModule = 0;
    status = module != nullptr;
}

char* Resource32::GetString(int id, char* text, int capacity)
{
    if (!status) return nullptr;
    if (!loadString(module, id, text, capacity)) {
        const char* src = badString;
        char* dest = text;
        while ((*dest++ = *src++) != 0) {}
    } else translation::resource(id,text,capacity);
    return text;
}

unsigned char* Resource32::GetTGA(int id, int* size)
{
    void* resource = findDialog(module, id, reinterpret_cast<int>(tgaClass));
    if (!resource) return nullptr;
    unsigned length = resourceSize(module, resource);
    void* data = loadDialog(module, resource);
    if (!data) return nullptr;
    auto* source = static_cast<unsigned char*>(lockDialog(data));
    if (size) *size = length;
    auto* result = static_cast<unsigned char*>(reserveBuffer(length));
    for (unsigned i = 0; i < length; ++i) result[i] = source[i];
    return result;
}

int CursorPresentation::ButtonDown(int button, int clear)
{
    bool swapped = systemMetric(23) != 0;
    int key = (button == 1) != swapped ? 2 : 1;
    int down = keyState(key) < 0;
    if (clear) windowManager->discardMouse(nullptr);
    return down;
}

static __forceinline void routeTracked(QueuedMessage& message)
{
    if (processTracked(&message) == 0x8000) {
        translateQueued(&message);
        dispatchQueued(&message);
    }
}

extern "C" int pumpTracked()
{
    QueuedMessage message;
    while (peekInput(&message, 0, 0, 0, 0)) {
        if (!getQueued(&message, 0, 0, 0)) return message.parameter;
        routeTracked(message);
    }
    return 0;
}

extern "C" int pumpUntil(unsigned duration)
{
    unsigned deadline = inputTicks() + duration;
    QueuedMessage message;
    while (inputTicks() < deadline) {
        if (!peekInput(&message, 0, 0, 0, 0)) continue;
        if (!getQueued(&message, 0, 0, 0)) return message.parameter;
        routeTracked(message);
    }
    return 0;
}
