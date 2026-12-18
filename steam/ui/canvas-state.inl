// Eight saved contexts, each with a 248-byte state and 48 bytes of
// per-slot space left untouched by save and restore.
struct CanvasState {
    unsigned long words[62];
    void push();
    void pop();
};
struct SavedContext {
    CanvasState state;
    unsigned char reserved[48];
};
static_assert(sizeof(SavedContext) == 296);

extern "C" {
    extern RasterLockOp lockState, unlockState;
    extern int stateDepth;
    extern SavedContext canvasStates[8];
    extern void* (__stdcall* findDialog)(void*, int, int);
    extern void* (__stdcall* loadDialog)(void*, void*);
    extern void* (__stdcall* lockDialog)(void*);
    extern float motionThreshold;
    extern int dialogHeight;
}

void CanvasState::push()
{
    lockState(rasterLockB);
    if (stateDepth < 8)
        __movsd(canvasStates[stateDepth++].state.words, words, 62);
    unlockState(rasterLockB);
}

void CanvasState::pop()
{
    lockState(rasterLockB);
    if (stateDepth) {
        --stateDepth;
        __movsd(words, canvasStates[stateDepth].state.words, 62);
    }
    unlockState(rasterLockB);
}

void* Resource32::dialog(int id, int*)
{
    void* resource = findDialog(module, id, 5);
    if (!resource) return nullptr;
    void* data = loadDialog(module, resource);
    return data ? lockDialog(data) : nullptr;
}

void WinMan::assignFont(AAFont* font)
{
    screen->font = reinterpret_cast<CanvasText*>(font);
    dialogFont = font;
    listInset = font->DialogWidth();
    dialogHeight = font->DialogHeight();
}

void CameraTransform::offset(float distance)
{
    if (distance >= motionThreshold || distance <= -motionThreshold) {
        const float delta[3] = {0, distance, 0};
        world.translate(delta);
        refresh();
    }
}
