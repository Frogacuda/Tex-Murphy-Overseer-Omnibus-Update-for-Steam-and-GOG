// Track addresses of pointer fields so replacing a surface updates all owners.
// A removal leaves a hole. Registration reuses the first hole before appending.
struct SurfaceLinks {
    int count;
    unsigned holes;

    __forceinline void replace(void*** slots, void* next, void* previous)
    {
        for (int i = 0; i < count; ++i)
            if (slots[i] && *slots[i] == previous) *slots[i] = next;
    }

    __forceinline void add(void*** slots, void** field)
    {
        if (!holes) {
            if (count >= 799) __debugbreak();
            slots[count++] = field;
            return;
        }
        for (int i = 0; i < count; ++i) {
            if (slots[i]) continue;
            slots[i] = field;
            --holes;
            break;
        }
    }

    __forceinline void remove(void*** slots, void** field)
    {
        for (int i = 0; i < count; ++i) {
            if (slots[i] != field) continue;
            slots[i] = nullptr;
            ++holes;
            break;
        }
    }
};

extern "C" {
extern SurfaceLinks canvasLinks, drawingLinks;
extern void** canvasFields[800];
extern void** drawingFields[800];

void RebaseCanvasPointers(void* next, void* previous) { canvasLinks.replace(canvasFields, next, previous); }
void RegisterCanvasPointers(void** field) { canvasLinks.add(canvasFields, field); }
void UnregisterCanvasPointers(void** field) { canvasLinks.remove(canvasFields, field); }

void ReplaceDrawingSurfaces(void* next, void* previous) { drawingLinks.replace(drawingFields, next, previous); }
void RegisterDrawingSurfaces(void** field) { drawingLinks.add(drawingFields, field); }
void UnregisterDrawingSurfaces(void** field) { drawingLinks.remove(drawingFields, field); }
}
