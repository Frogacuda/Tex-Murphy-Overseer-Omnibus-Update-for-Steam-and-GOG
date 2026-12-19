namespace actorGrid
{
using raster::Region;
using views::dispatch;
using views::invoke;
extern "C" P __fastcall InitializeActorPanel(P s, void *)
{
    invoke(gameEntry::initGameDialog, s, 1004, 0, 0);
    for (int j = 0; j < 10; ++j)
        invoke(0x42f0d0, s + 0x135 + j * 16);
    for (int j = 0; j < 10; ++j)
        invoke(0x4968d0, s + 0x337 + j * 113);
    at<P>(s, 0x0) = game<P>(0x52dc48);
    *game<P>(0x5677f7) = 0;
    for (int offset : {0x129, 0x12d, 0x7c1, 0x131, 0x7a1, 0x7a5, 0x1e9, 0x1ed, 0x1f1, 0x203, 12})
        at<int>(s, offset) = 0;
    s[0x1f9] = s[0x7d9] = 0;
    memset(s + 0x207, 0, 300);
    memset(s + 0x109, 0, 32);
    memset(s + 0x337, 0, 1130);
    memset(s + 0x7a9, 0, 16);
    auto load = game<P(__cdecl *)(P, P)>(gameEntry::loadPanelArt);
    at<P>(s, 0x101) = load(game<P>(0x5408f4), game<P>(0x5408e8));
    if (at<P>(s, 0x101))
        at<P>(s, 0x105) = load(game<P>(0x54090c), game<P>(0x540900));
    if (!at<P>(s, 0x101) || !at<P>(s, 0x105))
    {
        s[0x7d9] = 1;
        return s;
    }
    s[0x1fa] = 1;
    for (P canvas : {at<P>(s, 0x101), at<P>(s, 0x105)})
    {
        controlPaint::enableTransparency(canvas);
        at<Pixel>(canvas, 0xd4) = actionIcons::rgb(canvas, 252, 0, 252);
    }
    at<P>(s, 0x129) = *game<P *>(0x53e860);
    at<P>(s, 0x12d) = *game<P *>(0x53e864);
    invoke(0x496049, s, at<P>(s, 0x101));
    at<int>(s, 0x1d5) = at<int>(s, 0x1d9) = -1;
    at<int>(s, 0x1fb) = 0;
    at<P>(s, 0x1ff) = game<P>(0x540918);
    invoke(gameEntry::customizeDialog, s, at<P>(s, 0x101), 0, at<P>(s, 0x129), 8, 16, 0, 0, 640, 480);
    invoke(0x446526, game<P>(gameSlot::profile), s + 0x7c5);
    invoke(0x494aa9, s, game<P>(0x540928), game<P>(0x54091c), 2);
    return s;
}

extern "C" void __fastcall TickGridActor(P s, void *, P actor)
{
    if (at<int>(actor, 0xc) == 3)
    {
        ++at<int>(actor, 0x65);
        return;
    }
    if (at<int>(actor, 0xc) == 2)
        return;
    auto random = game<int(__cdecl *)()>(0x518c50);
    if (!at<int>(actor, 0x59))
    {
        at<int>(actor, 0x55) = random() % 3;
        if (at<int>(actor, 0x55) < 2)
        {
            invoke(0x4967ce, s, actor, -1);
            at<int>(actor, 0x59) = (random() & 3) * 20 + 1;
        }
        else
        {
            invoke(0x492dde, s, actor);
            at<int>(actor, 0x59) = random() % 10 + 10;
        }
    }
    --at<int>(actor, 0x59);
    P player = at<P>(s, 0x333);
    if (at<int>(player, 0x4) > 200 && at<int>(player, 0x14) / 2 < at<int>(player, 0x18))
        invoke(gameEntry::fireRailShot, s, actor);
    else if (at<int>(actor, 0x55) == 0 || at<int>(actor, 0x55) == 1)
    {
        int period = (at<int>(player, 0xc) ? 20 : 12) - at<int>(player, 0x4) / 80;
        if (random() % std::max(period, 1) < 3)
            invoke(gameEntry::fireRailShot, s, actor);
    }
    else if (at<int>(actor, 0x55) == 2 && random() % 3 == 0)
        invoke(gameEntry::fireRailShot, s, actor);
}

static void drawDots(P s, bool restore)
{
    controlPaint::Paint paint(nullptr);
    P panel = at<P>(s, 0x105), screen = paint.canvas;
    if (!restore)
        for (P canvas : {panel, screen})
            actionIcons::rgb(canvas, 255, 255, 255);
    // Undo in reverse order so overlapping points recover the original pixel.
    for (int n = 0; n < 30; ++n)
    {
        P dot = s + 0x207 + (restore ? 29 - n : n) * 10;
        int x = at<short>(dot, 0x0), y = at<short>(dot, 0x2);
        if (restore)
        {
            if ((dot[5] & 9) != 9)
                continue;
        }
        else if (!(dot[5] & 1) || unsigned(x) >= 640)
        {
            dot[5] &= 0xf7;
            continue;
        }
        unsigned pixel;
        controlPaint::position(panel, x, y);
        if (!restore)
        {
            at<unsigned>(dot, 6) = *invoke<unsigned *>(0x4a4954, panel, &pixel);
            dot[5] |= 8;
        }
        else
            at<unsigned>(panel, 0x90) = at<unsigned>(dot, 6);
        DrawPenPixel(panel, nullptr, &pixel);
        controlPaint::position(screen, x + at<int>(s, 0x14), y + at<int>(s, 0x18));
        if (restore)
            at<unsigned>(screen, 0x90) = at<unsigned>(dot, 6);
        DrawPenPixel(screen, nullptr, &pixel);
    }
}
extern "C" void __fastcall HighlightGridDots(P s, void *)
{
    drawDots(s, false);
}
extern "C" void __fastcall RestoreGridDots(P s, void *)
{
    drawDots(s, true);
}

extern "C" void __fastcall StartActorGrid(P s, void *)
{
    P screen = itemResources::screen();
    dispatch(s, 0xbc, (at<int>(screen, 0x8) - abs(at<int>(s, 0x1c) - at<int>(s, 0x14)) - 1) / 2,
             (at<int>(screen, 0xc) - abs(at<int>(s, 0x20) - at<int>(s, 0x18)) - 1) / 2);
    invoke(0x493efe, s, at<P>(s, 0x101));
    P archive = invoke<P>(gameEntry::openGameArchive, gameAbi::slot(gameSlot::packReader), game<P>(0x540938), 0);
    for (int j = 0; j < 8; ++j)
    {
        char name[32];
        sprintf_s(name, game<const char *>(0x540944), j);
        alignas(4) BYTE art[48]{};
        invoke(gameEntry::initArchivePicture, art, game<P>(0x540954), name, 0);
        P image = invoke<P>(gameEntry::tgaCanvas, art, 2, at<int>(screen, 0x10));
        at<P>(s, 0x109 + 4 * j) = image;
        invoke(gameEntry::destroyTga, art);
        at<P>(j < 4 ? game<P>(0x540840) : game<P>(0x540790), 21 * (j % 4)) = image;
    }
    invoke(gameEntry::closeStream, gameAbi::slot(gameSlot::packReader), archive);
    invoke(gameEntry::setFocusCapture, gameAbi::slot(gameSlot::windows), s, 1);
    dispatch(s, 0xac);
    at<P>(s, 0x333) = invoke<P>(0x494d16, s, 0, 0);
    invoke(0x4948df, s, at<P>(s, 0x333));
    at<int>(s, 0x1f5) = 1;
    at<P>(s, 0x7bd) = game<P(__cdecl *)(int, int)>(gameEntry::openSceneResource)(96, 19);
    if (!at<P>(s, 0x7bd))
        return;
    int cue = at<int>(s, 0x7b9) = AttachNarration(gameAbi::slot(gameSlot::mixer), nullptr, at<P>(s, 0x7bd));
    if (unsigned(cue) < 31)
        at<int>(s, 0x7c1) |= 1 << cue;
    StartCue(gameAbi::slot(gameSlot::mixer), nullptr, cue);
    invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
    invoke(0x4c801f, gameAbi::slot(gameSlot::windows), s, 0, 1000);
}

extern "C" P __fastcall AcquireGridActor(P s, void *, int kind, int pose)
{
    P actor = nullptr, oldest = nullptr;
    int age = 0;
    for (int n = 0; n < 10; ++n)
    {
        P candidate = s + 0x337 + n * 113;
        if (!at<int>(candidate, 0x61))
        {
            actor = candidate;
            break;
        }
        if (at<int>(candidate, 0xc) == 3 && at<int>(candidate, 0x65) > age)
        {
            oldest = candidate;
            age = at<int>(candidate, 0x65);
        }
    }
    if (!actor)
    {
        if (!oldest)
            return nullptr;
        actor = oldest;
        invoke(0x4965aa, s, actor);
        invoke(0x492a33, s, actor);
        Region box = at<Region>(actor, 0x34);
        if (box.left > box.right)
            std::swap(box.left, box.right);
        if (box.top > box.bottom)
            std::swap(box.top, box.bottom);
        invoke(0x49661c, s, box.left + at<int>(actor, 0x4), box.top + at<int>(actor, 0x8),
               box.right + at<int>(actor, 0x4), box.bottom + at<int>(actor, 0x8));
    }
    memset(actor, 0, 113);
    at<int>(actor, 0x61) = 5;
    at<int>(actor, 0x0) = kind;
    invoke(0x4961c2, s, actor, pose);
    at<int>(actor, 0x18) = at<int>(actor, 0x14) = kind ? 4 : 50;
    at<int>(actor, 0x10) = kind ? 10000 : 400;
    if (kind)
    {
        at<int>(actor, 0x4) = 600;
        ++at<int>(s, 0x1e9);
    }
    return actor;
}

extern "C" void __fastcall ActorGridKey(P s, void *, int key)
{
    if (s[0x1fa])
    {
        if (key == VK_ESCAPE)
            invoke(gameEntry::endDialog, s, 0);
        else
            invoke(0x49650d, s);
        return;
    }
    if (s[0x1f9] && key != VK_ESCAPE && key != VK_F1 && key != VK_F4)
        return;
    P actor = at<P>(s, 0x333);
    switch (key)
    {
    case VK_RIGHT:
        invoke(0x4967ce, s, actor, 1);
        return;
    case VK_LEFT:
        invoke(0x4967ce, s, actor, -1);
        return;
    case VK_UP:
    case VK_DOWN:
        if (!at<int>(actor, 0xc))
            invoke(0x492dde, s, actor);
        else if (at<int>(actor, 0xc) == 1)
            invoke(0x4964ce, s, actor);
        return;
    case VK_SPACE:
        invoke(gameEntry::fireRailShot, s, actor);
        return;
    case VK_ESCAPE:
        invoke(gameEntry::endDialog, s, 0);
        return;
    case VK_F1:
    case VK_F4:
        invoke(0x4c7ff1, gameAbi::slot(gameSlot::windows), 0, -1);
        if (key == VK_F1)
            invoke(gameEntry::showHelpRecord, gameAbi::slot(gameSlot::helpHistory), s, 924);
        else
            game<void(__cdecl *)()>(gameEntry::showHintPrompt)();
        invoke(0x4c807f, gameAbi::slot(gameSlot::windows), 0, -1);
        if (key == VK_F1)
            return;
        break;
    }
    if (key == s[0x7c7] || key == s[0x7c8])
        invoke(0x4964ce, s, at<P>(s, 0x333));
    else if (key == s[0x7c9])
        invoke(0x492dde, s, at<P>(s, 0x333));
}

extern "C" void __fastcall SetGridActorPose(P s, void *, P actor, int pose)
{
    P info = (at<int>(actor, 0x0) == 1 ? game<P>(0x540790) : game<P>(0x540840)) + 21 * pose;
    at<int>(actor, 0xc) = pose;
    P image = at<P>(actor, 0x20) = at<P>(info, 0x0);
    at<int>(actor, 0x1c) = at<int>(info, 0x8);
    at<int>(actor, 0x44) = at<int>(info, 0xc);
    memcpy(actor + 0x50, info + 16, 5);
    at<int>(actor, 0x4c) = 0;
    if (pose == 2 || pose == 3)
    {
        P shift = (at<int>(actor, 0x0) ? game<P>(0x5407e8) : game<P>(0x540898)) + (pose == 2 ? 16 : 0);
        if (pose == 3 && at<int>(actor, 0x0))
            ++at<int>(s, 0x1ed);
        at<int>(actor, 0x4) += at<int>(shift, 0x8);
        at<int>(actor, 0x48) = at<int>(shift, 0x0);
    }
    at<Region>(actor, 0x34) = {0, 0, at<int>(image, 0x8) / at<int>(info, 0x4) - 1, at<int>(image, 0xc) - 1};
    at<int>(actor, 0x8) = 293 - at<int>(image, 0xc);
}
} // namespace actorGrid
