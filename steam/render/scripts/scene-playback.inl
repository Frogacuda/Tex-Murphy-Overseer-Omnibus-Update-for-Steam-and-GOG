#include "../sequence-clock.h"

namespace scenePlayback
{
// Script object numbers start with two non-animated groups.
static P track(P scene, int id)
{
    if (!scene) return nullptr;
    int index = id - at<int>(scene, 0x44) - at<int>(scene, 0x48);
    P records = at<P>(scene, 0x90);
    return index < 0 || !records ? nullptr : records + 44 * index;
}

static P sequence(P view, int index)
{
    P scene = at<P>(view, 0x11c);
    if (!scene || index < 0 || index >= at<int>(scene, 0x68)) return nullptr;
    P records = at<P>(scene, 0xa0);
    return records ? records + 464 * index : nullptr;
}

extern "C" int __fastcall SequenceFrame(P view, void *, int index)
{
    P item = sequence(view, index);
    return item ? at<int>(item, 0x28) : 0;
}

extern "C" int __fastcall SequenceFinished(P view, void *, int index)
{
    P item = sequence(view, index);
    if (!item) return 1;
    P stream = at<P>(item, 0x38);
    return !stream || at<int>(item, 0x28) == at<int>(stream, 12);
}

extern "C" void __fastcall SceneTrackPlay(P scene, void *, int id, int mode)
{
    P item = track(scene, id);
    if (item) views::invoke<void>(0x513e33, item, mode);
}

extern "C" void __fastcall ViewTrackPlay(P view, void *, int id, int mode)
{
    return SceneTrackPlay(at<P>(view, 0x11c), nullptr, id, mode);
}

extern "C" int __fastcall SceneTrackPlaying(P scene, void *, int id)
{
    P item = track(scene, id);
    return item ? at<int>(item, 0x14) : 0;
}

extern "C" int __fastcall ViewTrackFinished(P view, void *, int id)
{
    return !SceneTrackPlaying(at<P>(view, 0x11c), nullptr, id);
}

extern "C" void __fastcall SceneTrackStop(P scene, void *, int id)
{
    P item = track(scene, id);
    if (item) views::invoke<void>(0x514213, item);
}

extern "C" void __fastcall ViewTrackStop(P view, void *, int id)
{
    return SceneTrackStop(at<P>(view, 0x11c), nullptr, id);
}

extern "C" int __fastcall SceneTrackCount(P scene, void *, int id)
{
    P item = track(scene, id);
    return item ? views::invoke<int>(0x513d9b, item) : -1;
}

extern "C" int __fastcall ViewTrackCount(P view, void *, int id)
{
    return SceneTrackCount(at<P>(view, 0x11c), nullptr, id);
}

extern "C" int __fastcall SceneTrackFrame(P scene, void *, int id)
{
    P item = track(scene, id);
    return item ? views::invoke<int>(0x513db7, item) : -1;
}

extern "C" int __fastcall ViewTrackFrame(P view, void *, int id)
{
    return SceneTrackFrame(at<P>(view, 0x11c), nullptr, id);
}

extern "C" void __fastcall SceneTrackSetFrame(P scene, void *, int id, int frame)
{
    P item = track(scene, id);
    if (item) views::invoke<void>(0x513dd2, item, frame);
}

extern "C" void __fastcall ViewTrackSetFrame(P view, void *, int id, int frame)
{
    return SceneTrackSetFrame(at<P>(view, 0x11c), nullptr, id, frame);
}

extern "C" void __fastcall SceneTrackDuration(P scene, void *, int id, int duration)
{
    P item = track(scene, id);
    if (item) views::invoke<void>(0x513d74, item, duration);
}

extern "C" void __fastcall ViewTrackDuration(P view, void *, int id, int duration)
{
    return SceneTrackDuration(at<P>(view, 0x11c), nullptr, id, duration);
}

extern "C" void __fastcall SceneTrackOrigin(P scene, void *, int id, P position)
{
    P item = track(scene, id);
    if (item) views::invoke<void>(0x514233, item, position);
}

extern "C" void __fastcall ViewTrackOrigin(P view, void *, int id, P position)
{
    return SceneTrackOrigin(at<P>(view, 0x11c), nullptr, id, position);
}

static SequenceClock &clockAt(P view, int index)
{
    return at<SequenceClock>(view, 0x9a0 + sizeof(SequenceClock) * index);
}

constexpr int paused = 4;
constexpr int once = 2;

extern "C" void __fastcall TickSceneSequences(P view, void *, unsigned elapsed)
{
    P scene = at<P>(view, 0x11c);
    if (!at<int>(view, 0x924) || !scene) return;
    P context = views::invoke<P>(0x509d86, scene);
    for (int i = 0; i < at<int>(scene, 0x68); ++i) {
        P item = sequence(view, i);
        if (!item) break;
        int &flags = at<int>(item, 0x24);
        if (!(flags & paused) && clockAt(view, i).tick(elapsed))
            views::invoke(0x511901, item, context, 1);
        if ((flags & once) && SequenceFinished(view, nullptr, i))
            flags &= paused;
    }
}

extern "C" void __fastcall StartSceneSequence(P view, void *, int index)
{
    P item = sequence(view, index);
    if (!item) return;
    at<int>(item, 0x28) = 0;
    P context = views::invoke<P>(0x509d86, at<P>(view, 0x11c));
    views::invoke(0x511901, item, context, 1);
    auto &clock = clockAt(view, index);
    clock.remaining = clock.interval;
}

extern "C" void __fastcall SetSequenceMode(P view, void *, int index, int mode)
{
    if (P item = sequence(view, index)) {
        int &flags = at<int>(item, 0x24);
        flags = (flags & paused) | (mode == once ? once : 1);
    }
}

extern "C" void __fastcall PauseSceneSequence(P view, void *, int index)
{
    if (P item = sequence(view, index)) at<int>(item, 0x24) |= paused;
}

extern "C" void __fastcall ResumeSceneSequence(P view, void *, int index)
{
    if (P item = sequence(view, index)) {
        at<int>(item, 0x24) &= ~paused;
        auto &clock = clockAt(view, index);
        clock.remaining = clock.interval;
    }
}

extern "C" void __fastcall RestartSceneSequence(P view, void *, int index)
{
    StartSceneSequence(view, nullptr, index);
    ResumeSceneSequence(view, nullptr, index);
}

extern "C" void __fastcall SetViewTrackFlag(P view, void *, int index, int flag)
{
    if (P scene = at<P>(view, 0x11c)) SetSceneTrackFlag(scene, nullptr, index, flag);
}

extern "C" int __fastcall ViewModeAvailable(P view, void *)
{
    return at<int>(view, 0x1a4) != 4;
}

extern "C" void __fastcall SelectSceneSlot(P scene, void *, int index)
{
    int count = *game<int *>(0x561b00);
    if (index >= count) index = count - 1;
    if (index < 0) index = 0;
    at<int>(scene, 0x24) = index;
    at<P>(scene, 0x20) = game<P *>(0x561b08)[index];
}

extern "C" void __fastcall SetSceneMotionFlag(P scene, void *, int index, int flag)
{
    if (!at<int>(scene, 0x38) || index < 0) return;
    P list = at<P>(scene, 0x74);
    if (list && index < at<int>(list, 0)) at<int *>(list, 4)[index] = flag;
}

extern "C" void __fastcall SetViewMotionFlag(P view, void *, int index, int flag)
{
    if (P scene = at<P>(view, 0x11c)) SetSceneMotionFlag(scene, nullptr, index, flag);
}

extern "C" P __fastcall SceneItemAt(P view, void *, int index)
{
    P scene = at<P>(view, 0x11c);
    if (!scene || index < 0 || index >= at<int>(scene, 0x6c)) return nullptr;
    return at<P *>(scene, 0xac)[index];
}

extern "C" int __fastcall ViewForwardEvent(P view, void *, int a, int b, int c)
{
    return views::dispatch<int>(at<P>(view, 0x114), 0x20, a, b, c);
}
}

namespace scenePlayback
{
static int mark(P view, int index, bool enabled)
{
    P scene = at<P>(view, 0x11c);
    if (index < 0 || !scene) return 0;
    P flags = at<P>(scene, 0x12c);
    unsigned &bits = at<unsigned *>(flags, 8)[index / 32];
    unsigned mask = 1u << (index % 32);
    if (enabled) bits |= mask;
    else bits &= ~mask;
    return 0;
}

extern "C" int __fastcall ClearSceneBit(P view, void *, int index)
{
    return mark(view, index, false);
}

extern "C" int __fastcall SetSceneBit(P view, void *, int index)
{
    return mark(view, index, true);
}

extern "C" HRESULT __fastcall SceneObjectPoint(P view, void *, int id, short *point)
{
    if (!point) return E_INVALIDARG;
    P scene = at<P>(view, 0x11c);
    if (P item = track(scene, id)) {
        float position[3]{};
        views::invoke(0x514233, item, position);
        // World space is Y-up. The script stores height last.
        point[0] = static_cast<short>(position[0] * 16.f);
        point[1] = static_cast<short>(position[2] * 16.f);
        point[2] = static_cast<short>(position[1] * 16.f);
    }
    return S_OK;
}

extern "C" P __fastcall SceneVariant(P view, void *, int id)
{
    P scene = at<P>(view, 0x11c);
    if (id < 0 || !scene) return nullptr;
    P group = at<P>(scene, 0xa4) + 20 * id;
    int count = at<int>(group, 0);
    int choice = at<int>(group, 4);
    if (choice >= count) choice = count - 1;
    if (choice < 0 || choice >= 3) return nullptr;
    return at<P>(scene, 0x94) + 36 * at<int>(group, 8 + choice * 4);
}

extern "C" void __fastcall FreeSceneStorage(P view, void *)
{
    auto release = game<void(__cdecl *)(P)>(gameEntry::freeGameObject);
    if (P data = at<P>(view, 0x118)) {
        views::invoke(0x50e38e, data);
        release(data);
    }
}
}

extern "C" void __fastcall LinkSceneSequences(P scene, void *)
{
    int sequences = at<int>(scene, 0x68);
    if (sequences <= 0) return;
    P group = at<P>(scene, 0xa4);
    for (int i = 0; i < at<int>(scene, 0x60); ++i, group += 20) {
        P variant = at<P>(scene, 0x94) + 36 * at<int>(group, 8);
        int flags = at<int>(variant, 0x14);
        if (!(flags & 2)) continue;
        int index = at<int>(variant, 0x18);
        if (index < 0 || index >= sequences) continue;
        P item = at<P>(scene, 0xa0) + 464 * index;
        at<int>(item, 0x14) |= flags;
        at<int>(item, 0x20) = at<int>(variant, 0x20);
    }
}

extern "C" void __fastcall CloseSceneStream(P scene, void *, int reset)
{
    HFILE &file = at<HFILE>(scene, 0);
    if (file) _lclose(file);
    file = 0;
    P &buffer = at<P>(scene, 0x1c);
    if (buffer) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(buffer);
    buffer = nullptr;
    if (!reset) return;
    P item = at<P>(scene, 0xa0);
    for (int i = 0; i < at<int>(scene, 0x68); ++i, item += 464)
        views::invoke(0x511901, item, at<P>(scene, 0x20), 1);
}
