extern "C" void __fastcall StartSceneView(P view, void *)
{
    game<gameAbi::Method<int, int>>(gameEntry::closeMovie)(gameAbi::slot(gameSlot::movies), 1);
    game<gameAbi::Method<void>>(0x40484b)(view);
}

extern "C" void __cdecl FinishInventoryDrag()
{
    int &active = *game<int *>(0x53c7b8);
    if (!active) return;
    DragEnd();
    // The compositor owns the background. Only the item image belongs
    // to the drag operation and needs its deleting destructor called.
    P &image = *game<P *>(0x53c770);
    if (image)
    {
        using Destroy = void *(__thiscall *)(P, unsigned);
        at<Destroy>(at<P>(image, 0), 0x20)(image, 1);
        image = nullptr;
    }
    active = 0;
    at<short>(*game<P *>(0x53f578), 0x31e) = -1;
}

extern "C" void __fastcall CancelSceneDrag(P, void *, unsigned, unsigned)
{
    FinishInventoryDrag();
}

extern "C" const char *__stdcall GetErrorString(unsigned);
extern "C" void __cdecl ShowMusicError()
{
    using Message = int(__thiscall *)(P, const char *, const char *, unsigned);
    auto message = GetErrorString(*game<unsigned *>(0x53a888));
    game<Message>(gameEntry::windowMessageDialog)(at<P>(gameAbi::slot(gameSlot::windows), 4), message, nullptr, 2);
}

extern "C" void __cdecl ReleaseGameView()
{
    ReleaseCanvas(gameAbi::slot(gameSlot::video));
    RedrawWindow(nullptr, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

// Slot zero is the automatic resume file, independent of named saves.
METHOD RestoreResumeSlot(P state, void *)
{
    unsigned char header[256]{};
    return ReadScene(state, nullptr, game<char *>(0x540708), header, 1) == 0;
}

extern "C" void __fastcall StoreResumeSlot(P state, void *)
{
    char description[256]{};
    using LoadText = gameAbi::Method<char *, int, char *, int>;
    game<LoadText>(gameEntry::getString)(gameAbi::slot(gameSlot::resources), 23, description, sizeof(description));
    at<unsigned char>(state, 0x2001) = 0;
    WriteScene(state, nullptr, game<char *>(0x540708), description);
}

extern "C" void __fastcall RefreshSpeech(P owner, void *)
{
    VoicePaint(owner, nullptr, 1);
}

extern "C" void __fastcall FinishWindowPaint(P manager, void *)
{
    game<gameAbi::Method<void>>(0x4a3be8)(at<P>(manager, 0x1c));
    EndCanvas(at<P>(manager, 0x1c), nullptr, manager + 0x24);
    Painted(at<P>(manager, 0xd4), nullptr);
}

extern "C" void __fastcall SetButtonImage(P button, void *, int resource, int flags)
{
    // The filename overload consumes the resource ID when set.
    *game<int *>(0x55eab8) = resource;
    char name[12]{};
    game<gameAbi::Method<void, char *, int>>(0x4c8b5f)(button, name, flags);
}

extern "C" void __fastcall ReadCursorPosition(P, void *, LONG *x, LONG *y)
{
    POINT point{};
    if (GetPoint(&point))
    {
        *x = point.x;
        *y = point.y;
    }
}

extern "C" void __fastcall LimitCursor(P, void *, int left, int top, int right, int bottom)
{
    RECT bounds{left, top, right, bottom};
    Confine(&bounds);
}
