namespace travelActions
{
using raster::Region;
using views::dispatch;
using views::invoke;
extern "C" void __fastcall PollMotionWindow(P s, void *, int)
{
    if (!*game<P>(0x569630) || invoke<int>(0x4bf372, s))
        return;
    unsigned char keys[20]{};
    MotionBindings(game<P>(gameSlot::profile), nullptr, keys);
    if (*game<P>(0x567735))
        return;
    auto held = [&](int slot) { return GetAsyncKeyState(keys[slot]) != 0; };
    float speed = held(14) ? 3.f : 1.f;
    if (held(12))
        speed = 2.f;
    if (held(15))
        speed = .25f;
    for (int slot : {0, 1, 5, 6, 9, 10, 11, 2, 4, 7, 8, 3})
    {
        if (!held(slot))
            continue;
        using D = controls::Direction;
        constexpr D actions[] = {D::Forward, D::Back, D::Up, D::None, D::Down, D::YawLeft,
                                D::YawRight, D::Left, D::Right, D::PitchUp, D::None, D::PitchDown};
        P scene = gameAbi::slot(gameSlot::scene);
        if (slot == 10 || slot == 3)
            (slot == 10 ? viewMotion::CenterPitch : viewMotion::CenterHeight)(scene, nullptr);
        else
            controls::moveScene(scene, actions[slot], speed, true);
    }
    if ((GetAsyncKeyState(VK_ESCAPE) | GetAsyncKeyState(VK_RETURN) | GetAsyncKeyState(VK_SPACE)) & 0x8000)
    {
        StopCue(gameAbi::slot(gameSlot::mixer), nullptr, at<int>(gameAbi::slot(gameSlot::script), 0x98d));
        at<int>(gameAbi::slot(gameSlot::script), 0x98d) = -1;
    }
}

extern "C" void __fastcall PageWindowClick(P s, void *, P button, int event)
{
    int id = at<int>(button, 0x24);
    auto show = [&](int page, bool remember = true) {
        if (page < 0 || !helpEvents::selectPage(s, page)) return false;
        if (remember) invoke(0x421764, gameAbi::slot(gameSlot::helpHistory), page);
        return true;
    };
    switch (id)
    {
    case 2:
        invoke(gameEntry::endDialog, s, 2);
        break;
    case 0x802:
        if (event == 500) {
            P list = at<P>(s, 0x105);
            int row = invoke<int>(0x44d693, list);
            if (row >= 0 && row < invoke<int>(0x4e54fe, at<P>(list, 0)))
                show(invoke<int>(0x44d66d, list, row));
        }
        break;
    case 0x808:
        show(30);
        break;
    case 0x80b:
    case 0x80c: {
        P history = gameAbi::slot(gameSlot::helpHistory);
        int &position = at<int>(history, 0x2f3);
        int previous = position;
        int page = invoke<int>(id == 0x80b ? 0x421838 : 0x421884, history);
        if (!show(page, false)) position = previous;
        break;
    }
    case 0x809:
    case 0x80a:
    case 0x831: {
        int size = id == 0x809 ? 319 : id == 0x80a ? 269 : 261;
        P dialog = helpEvents::allocate(size);
        if (!dialog)
            return;
        invoke(id == 0x809 ? 0x41f722 : id == 0x80a ? 0x41fc51 : 0x41f490, dialog, button);
        invoke(gameEntry::runModalDialog, dialog);
        if (id == 0x809)
            show(invoke<int>(0x4c23ce, dialog));
        if (id == 0x80a)
        {
            at<unsigned char>(s, 0x111) = 0;
            int page = invoke<int>(0x4c23ce, dialog);
            if (show(page, false))
            {
                P history = gameAbi::slot(gameSlot::helpHistory);
                if (unsigned(at<int>(dialog, 0x109)) < at<unsigned>(history, 0x2f7))
                    at<int>(history, 0x2f3) = at<int>(dialog, 0x109);
            }
        }
        dispatch(dialog, 0x9c, 1);
        break;
    }
    }
}

extern "C" void __fastcall FillTravelPanel(P s, void *)
{
    *game<P>(0x53b28a) = *game<P>(0x53b28d) = (*game<P>(0x567cf3) & 3) == 1 ? 34 : 10;
    P list = game<P>(0x56872b);
    int start = at<short>(list, 0x2), total = at<short>(list, 0x0);
    int count = start >= 0 && unsigned(total) <= travelList::flags ? total - start : 0;
    for (int j = 0; j < at<int>(s, 0xd6); ++j)
    {
        int place = j < count ? travelList::place(game<P>(0x53b2b0), at<short>(list, 10 + 2 * (j + start))) : -1;
        invoke(0x425552, s, j, place);
    }
    invoke(0x42604a, s, at<int>(s, 0xd2));
    P nearby = at<int>(s, 0xd2) < 0 ? game<P>(0x53b11c)
                                    : at<P>(game<P>(0x53b128), 4 * game<P>(0x53b13c)[9 * at<int>(s, 0xd2)]);
    int slot = 6;
    for (int j = 0; j < 6 && nearby[j] != 255; ++j)
    {
        int place = nearby[j];
        if (game<P>(0x5686ab)[game<P>(0x53b13a)[place * 9]] == 1)
            invoke(0x425552, s, slot++, place);
    }
    while (slot < 12)
        invoke(0x425552, s, slot++, -1);
    at<unsigned char>(s, 0x10a) = installedMedia::mask;
}

extern "C" void __fastcall TravelToPlace(P s, void *, int automatic)
{
    if (automatic)
    {
        bool chapter = *game<P>(0x567735) != 0;
        int current = chapter ? *game<unsigned short *>(0x567733) : *game<unsigned short *>(0x567730);
        for (int n = 0; n < 41; ++n)
            if (game<P>(0x53b138)[9 * n + (chapter ? 5 : 6)] == current)
            {
                at<int>(s, 0xd2) = n;
                break;
            }
    }
    if (at<int>(s, 0xd2) < 0)
        return;
    if (invoke<int>(0x4147f1, gameAbi::slot(gameSlot::script), 175, 0))
    {
        *game<P>(0x5677f7) = 1;
        invoke(0x454269, gameAbi::slot(gameSlot::script));
        if (!*game<P>(0x5677f7))
            return;
    }
    if (!automatic && !invoke<int>(0x4277f7, s))
        return;
    P place = game<P>(0x53b138) + 9 * at<int>(s, 0xd2);
    invoke(0x4276f4, s);
    auto panel = []() { return at<P>(gameAbi::slot(gameSlot::rootView), 0xc0); };
    at<int>(panel(), 0x108) = 0;
    if (at<int>(panel(), 0x90) == 6)
        at<int>(panel(), 0x90) = 5;
    invoke(0x407451, panel(), 0);
    invoke(gameEntry::foldPane, panel(), 0);
    invoke(0x407491, panel(), 0);
    if (place[5] != 255)
        invoke(gameEntry::loadGameChapter, gameAbi::slot(gameSlot::chapter), int(place[5]), int(place[7]), 0);
    else if (place[6] != 255)
        invoke(0x483563, *game<P *>(0x53e858), int(place[6]), int(place[7]), 0);
}
} // namespace travelActions
