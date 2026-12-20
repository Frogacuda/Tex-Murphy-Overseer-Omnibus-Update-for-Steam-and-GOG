#include "lifetime.h"

// Each cleanup has a distinct thiscall target. Keep the deleting flag and
// return convention of the original vtable, including non-deleting calls.
#define CLEANUP(Type, target) \
    __pragma(comment(linker, "/alternatename:?destroy@" #Type "@@QAEXXZ=" target)) \
    struct Type { void destroy(); void* dispose(unsigned flags); }; \
    void* Type::dispose(unsigned flags) { \
        destroy(); \
        if (flags & 1) releaseStorage(this); \
        return this; \
    }
#include "cleanup.inc"
#undef CLEANUP

#pragma pack(push, 1)
struct MovieCaptionStorage {
    void* data;
    unsigned char enabled, reserved[4];
    int position, length;
    unsigned char text[0x535 - 0x11];
    unsigned counters[2], bounds[4];
    MovieCaptionStorage();
    ~MovieCaptionStorage();
};
#pragma pack(pop)
MovieCaptionStorage::~MovieCaptionStorage() { releaseStorage(data); }

struct DisplayBuffer {
    char reserved[16];
    void* data;
    void release();
};
void DisplayBuffer::release() { releaseStorage(data); }

extern "C" int sequenceDefault;
#pragma pack(push,1)
struct MovieSequenceView {
    int active;
    void* data;
    char gap[0x88 - 8];
    int current, reserved;
    void* offsets;
    int count, position, last;
    int flags;
    unsigned char enabled;
    int start, end, elapsed, setting;
    MovieSequenceView();
    ~MovieSequenceView();
    void Clear();
};

#pragma pack(pop)
MovieSequenceView::MovieSequenceView()
    : active(0), data(nullptr), current(-1), reserved(0), offsets(nullptr),
      count(0), position(0), last(-1), flags(0), enabled(0), start(0), end(0),
      elapsed(0), setting(sequenceDefault) {}

void MovieSequenceView::Clear()
{
    if (!active) return;
    if (data) releaseStorage(data);
    if (offsets) releaseStorage(offsets);
    data = offsets = nullptr;
    position = count = 0;
    last = current = -1;
    active = 0;
}

MovieSequenceView::~MovieSequenceView() { Clear(); }
