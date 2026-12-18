// These views own resources that must be released before their base class.
// Use the host compiler's unwind handling for the base, including failed cleanup.
namespace viewCleanup {
using Address = unsigned;
#ifdef TEST_FINISH
#define FINISH(name, va, table, base) extern "C" unsigned char finishTable##name[4];
#include "finish-views.inc"
#undef FINISH
#define VIEW_TABLE(name, table) finishTable##name
#else
static unsigned char* address(Address va)
{
    return reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr)) + (va - 0x400000);
}
#define VIEW_TABLE(name, table) address(table)
static void* manager() { return *reinterpret_cast<void**>(address(0x53e83c)); }
static void* resources() { return *reinterpret_cast<void**>(address(0x53e844)); }
static void freeBlock(void* p) { reinterpret_cast<void(__cdecl*)(void*)>(address(0x424b8a))(p); }
template<class... Args>
static void invoke(Address va, void* self, Args... args)
{
    using Entry = void(__thiscall*)(void*, Args...);
    reinterpret_cast<Entry>(address(va))(self, args...);
}
#endif

struct View {
    unsigned char* self;
    void*& field(unsigned offset) { return *reinterpret_cast<void**>(self + offset); }
    int integer(unsigned offset) { return *reinterpret_cast<int*>(self + offset); }
    void dispose(unsigned offset, unsigned slot)
    {
        using Release = void(__thiscall*)(void*,int);
        if (void* p = field(offset)) (*reinterpret_cast<Release**>(p))[slot/4](p,1);
    }
    void image(unsigned offset) { dispose(offset, 0x20); }
    void child(unsigned offset) { dispose(offset, 0x9c); }
    void killTimers() { invoke(0x4c7f95, manager(), self, -1); }
    void clearFocus() { invoke(0x4c7e0d, manager(), 0, 0); }
    void releaseFont(unsigned offset) { invoke(0x4da4b2, resources(), field(offset)); }
    void font(unsigned offset, bool unconditional = false)
    {
        if (unconditional || field(offset)) {
            invoke(0x4da52a, resources(), field(offset));
            invoke(0x4da781, resources(), field(offset));
        }
    }
    void owned(unsigned offset, Address destroy)
    {
        if (void* p = field(offset)) {
            invoke(destroy, p);
            freeBlock(p);
        }
    }

    void killTimer() { invoke(0x4c80ad, manager(), 0, self); }
    void buffer(unsigned offset) { if (void* p = field(offset)) freeBlock(p); }

    void releaseCursorPuzzle()
    {
        killTimers();
        invoke(0x4d4eee, *reinterpret_cast<void**>(static_cast<unsigned char*>(manager())+0xd4));
        freeBlock(field(0x51f));
        image(0x59c);
        image(0x57c);
        image(0xb5c);
        for(int i=3;i>0;--i) buffer(0x4db+4*i);
    }
    void releaseScoreImages()
    {
        child(0x1278);
        image(0x1274);
        font(0x1270);
        for (int i=0; i<8; ++i) image(0x120b+4*i);
    }
    void releaseCursorControls()
    {
        owned(0x9c,0x4e2310);
        owned(0xa0,0x4e2310);
        image(0x84);
        child(0xb0);
        child(0xac);
        child(0xc0);
        child(0xb8);
        child(0xb4);
        child(0xbc);
        child(0xc4);
    }
    void releaseHelpText() { owned(0x105,0x44d080); font(0x11a,true); }
    void releaseBufferedArt() { buffer(0xfc); buffer(0x100); image(0x104); image(0x110); }
    void releaseCursorArt()
    {
        image(0xf0);
        image(0xf8);
        buffer(0xe8);
        buffer(0xec);
        image(0xf4);
        owned(0x134,0x4e2310);
    }
    void releaseNavControls() { buffer(0x11c); for (int i=0; i<13; ++i) child(0xe8+4*i); }
    void releasePanelBuffer() { if (integer(0x84)) { buffer(0xa1); image(0x8c); } }
    void releaseButton()
    {
        image(0x84);
        image(0x88);
        image(0x97);
        image(0x8c);
        buffer(0xa3);
        image(0x9b);
        self[0xa1]=0xff;
        if (self[0x96]) killTimer();
    }
    void releaseEntry() { image(0x84); if (integer(0xa0)) killTimer(); field(0xa0)=nullptr; }
    void releaseCheckArt()
    {
        if (integer(0xe9)) killTimer();
        if (self[0xe5]&1) image(0x90);
        if (self[0xe5]&2) image(0x84);
        if (self[0xe5]&4) image(0x88);
        if (self[0xe5]&8) image(0x8c);
    }
    void releaseList() { buffer(0xb0); buffer(0xd8); child(0xdc); if (integer(0xcc)) killTimer(); }
    void releaseListDialog() { buffer(0x101); buffer(0x105); if (integer(0x111)>=0) killTimer(); }
    void releaseScroll() { if (integer(0xb4)) killTimer(); image(0x84); }
    void releaseBackdrop() { image(0x84); }
    void releaseMovieView() { freeBlock(field(0xec)); }
    void releaseFontPuzzle() { font(0x133b); image(0x1343); image(0x135f); }
    void releaseFourFrames() { child(0x105); for (int i=0; i<4; ++i) image(0x109+4*i); }
    void releaseTwinImage() { image(0x105); image(0x101); }
    void releaseRowBuffers() { for (int i=0; i<integer(0x4df); ++i) freeBlock(field(0x4fc+4*i)); }
    void releaseSharedArt() { image(0x10d); }
    void releaseTimerText() { invoke(0x41c25c, self); releaseFont(0xc8); }
    void releaseTimedPattern() { killTimers(); }
    void releaseThreeImages() { image(0x21e); image(0x226); image(0x222); font(0x22a, true); }
    void releaseHiddenView() { invoke(0x4bf0c2, self, 1); }
    void releaseSelection() { owned(0x108, 0x46ba8d); }
    void releaseTileImage() { image(0x120b); }
    void releaseFocusPattern() { killTimers(); if (self[0xc9f] & 1) clearFocus(); }
    void releasePatternFont() { font(0x605); }
    void releaseDialogSelection() { owned(0x101, 0x46ba8d); }
    void releaseWallImage() { image(0x120b); }
    void releaseTimedFont() { killTimers(); releaseFont(0x8c); }
    void releasePictureTimer() { killTimers(); invoke(0x481d85, self); }
    void releasePatternArt() { font(0x4df); image(0x4db); clearFocus(); }
    void releaseTimedArt() { killTimers(); clearFocus(); image(0x4db); }
    void releaseImageButton() { invoke(0x49ac17, self); }
    void releaseCaptionChild() { owned(0x105, 0x4e96f8); field(0x105) = nullptr; }
    void releaseCombo() { child(0xac); }
};

template<void (View::*release)(), Address base>
static void finish(unsigned char* self, void* table)
{
    View view{self};
    view.field(0) = table;
#if !defined(TEST_FINISH) || defined(TEST_FINISH_UNWIND)
    __try { (view.*release)(); }
    __finally { invoke(base, self); }
#else
    (view.*release)();
    invoke(base, self);
#endif
}

#define FINISH(name, va, table, base) \
    extern "C" void __fastcall finish##name(unsigned char* self, unsigned) \
    { finish<&View::release##name, base>(self, VIEW_TABLE(name, table)); }
#include "finish-views.inc"
#undef FINISH
#undef VIEW_TABLE
}
