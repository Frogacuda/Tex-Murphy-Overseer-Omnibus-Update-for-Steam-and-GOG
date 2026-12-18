#include "heap-layout.h"
extern "C" {
    extern void* (__stdcall *allocateSegment)(unsigned,unsigned);
    extern void* (__stdcall *lockSegment)(void*);
    extern unsigned segmentBytes,segmentsReady,segmentCount,segmentCursor,segmentLimit;
    extern GameSegment firstSegment;

    int createSegment(GameSegment* segment)
    {
        constexpr unsigned size=512*1024;
        auto* block=static_cast<GameSegment::Block*>(lockSegment(allocateSegment(2,size)));
        segment->base=block;
        if (!block) return 0;
        segmentBytes+=size;
        __stosd(reinterpret_cast<unsigned long*>(block),0xcdcdcdcd,size/4);
        block->marker=0xbebaad1b;
        block->used=block->distanceToPrevious=0;
        block->bytes=size-sizeof(*block);
        segment->end=reinterpret_cast<unsigned char*>(block)+size;
        segment->available=block;
        segment->bytes=size;
        segment->flags=0;
        return 1;
    }
    int startSegments()
    {
        segmentCount=segmentCursor=0;
        segmentLimit=1;
        createSegment(&firstSegment);
        segmentsReady=1;
        return 1;
    }
}
