#include "puzzle-cue.h"

extern "C" void __fastcall StartCue(P, void *, int);
namespace overseer { bool puzzleCueActive(P, int); }

namespace puzzle
{
static_assert(sizeof(Cue) == 8);
struct Bank {
    void free(P p) { game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(p); }
    void destroy(P p)
    {
        views::invoke(0x4f392c, p);
        free(p);
    }
    int read(char *archive, char *member, P *samples)
    {
        return views::invoke<int>(gameEntry::readArchiveMember, gameAbi::slot(gameSlot::packReader), archive, member, samples);
    }
    P create(P samples)
    {
        P storage = views::allocate(8);
        if (!storage) return nullptr;
        P record = views::invoke<P>(0x4f3900, storage);
        at<P>(record, 4) = samples;
        return record;
    }
};

template<unsigned Offset, int Count>
struct SoundSlots {
    static void load(P self, char *archive, char *name, int index)
    {
        if (index < 0 || index >= Count) return;
        Bank bank;
        at<Cue>(self, Offset + index * sizeof(Cue)).load(bank, archive, name);
    }
    static void play(P self, int index, int wait, int &channels)
    {
        if (index < 0 || index >= Count) return;
        P record = at<Cue>(self, Offset + index * sizeof(Cue)).record;
        P mixer = gameAbi::slot(gameSlot::mixer);
        if (!record || !mixer) return;
        int channel = views::invoke<int>(0x4f1f54, mixer, record, 1, -1);
        if (channel < 0) return;
        if (channel < 31) channels |= 1 << channel;
        StartCue(mixer, nullptr, channel);
        // Keep the cursor responsive without dispatching another puzzle timer.
        while (wait && overseer::puzzleCueActive(mixer, channel)) InstructionClock();
    }
    static void clear(P self, int &channels)
    {
        for (int i = 0; i < 31 && channels; ++i, channels >>= 1)
            if (channels & 1) views::invoke(0x4f266d, gameAbi::slot(gameSlot::mixer), i);
        Bank bank;
        for (int i = 0; i < Count; ++i)
            at<Cue>(self, Offset + i * sizeof(Cue)).release(bank);
    }
};
using Panel = SoundSlots<0x117d, 15>;
using Pattern = SoundSlots<0x1c9, 15>;
using Tile = SoundSlots<0x7a9, 2>;

static P manager() { return gameAbi::slot(gameSlot::windows); }
static P cursor() { return at<P>(manager(), 0xd4); }
static void beginClose(P self, unsigned table)
{
    at<P>(self, 0) = game<P>(table);
    views::invoke(0x4c7f95, manager(), self, -1);
}
static void dispose(P object, unsigned method = 0x20)
{
    if (!object) return;
    using Destroy = gameAbi::Method<P, int>;
    at<Destroy>(at<P>(object, 0), method)(object, 1);
}
static void freeFont(P font)
{
    if (font) views::invoke(0x4da4b2, gameAbi::slot(gameSlot::resources), font);
}
static void closeCaptured(P self)
{
    views::invoke<P>(gameEntry::setFocusCapture, manager(), P{}, 0);
    views::invoke(0x4c21e5, self);
}
}

extern "C" void __fastcall LoadPanelCue(P self, void *, char *archive, char *name, int index)
{
    puzzle::Panel::load(self, archive, name, index);
}
extern "C" void __fastcall LoadPatternCue(P self, void *, char *archive, char *name, int index)
{
    puzzle::Pattern::load(self, archive, name, index);
}
extern "C" void __fastcall LoadTileCue(P self, void *, char *archive, char *name, int index)
{
    puzzle::Tile::load(self, archive, name, index);
}

extern "C" void __fastcall FinishScenePanel(P self, void *)
{
    using namespace puzzle;
    beginClose(self, 0x52b588);
    Panel::clear(self, at<int>(self, 0x11ff));
    dispose(at<P>(self, 0x10c8), 0x9c);
    if (at<int>(self, 0x544))
    {
        views::invoke(gameEntry::showGamePointer, cursor());
        views::invoke(0x4d4eee, cursor());
    }
    dispose(at<P>(self, 0x109));
    for (auto offset : {0x125, 0x129})
        if (P data = at<P>(self, offset)) Bank{}.free(data);
    for (int i = 0; i < at<int>(self, 0x10d9); ++i)
        dispose(at<P>(self, 0x10dd + 4*i));
    freeFont(at<P>(self, 0x540));
    dispose(at<P>(self, 0x101));
    dispose(at<P>(self, 0x105));
    closeCaptured(self);
}

extern "C" void __fastcall FinishPatternScreen(P self, void *)
{
    using namespace puzzle;
    beginClose(self, 0x52b998);
    Pattern::clear(self, at<int>(self, 0x24b));
    for (int i = 0; i < at<int>(self, 0x189); ++i)
        dispose(at<P>(self, 0x139 + 8*i));
    dispose(at<P>(self, 0x1b9), 0x9c);
    freeFont(at<P>(self, 0x196));
    dispose(at<P>(self, 0x101));
    views::invoke(0x4c21e5, self);
}

extern "C" void __fastcall FinishTileScreen(P self, void *)
{
    using namespace puzzle;
    beginClose(self, 0x52dc48);
    if (self[0x1fa]) views::invoke(gameEntry::showGamePointer, cursor());
    Tile::clear(self, at<int>(self, 0x7c1));
    for (int i = 0; i < 8; ++i)
        dispose(at<P>(self, 0x109 + 4*i));
    dispose(at<P>(self, 0x105));
    dispose(at<P>(self, 0x101));
    closeCaptured(self);
}
