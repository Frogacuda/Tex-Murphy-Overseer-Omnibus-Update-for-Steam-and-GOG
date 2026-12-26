namespace pageSetup
{
using raster::Region;
using views::dispatch;
using views::invoke;
extern "C" void __fastcall InventoryScrollBounds(P s, void *)
{
    int x = (at<int>(s, 0x90) == 8 ? at<int>(s, 0xc0) : at<int>(s, 0x14)) + *game<int *>(0x564838);
    int y = at<int>(s, 0x18) + at<int>(s, 0x104) + *game<int *>(0x564834);
    int right = x + *game<int *>(0x56483c), bottom = y + *game<int *>(0x564840);
    at<Region>(s, 0x11c) = {std::min(x, right), std::min(y, bottom), std::max(x, right), std::max(y, bottom)};
}

extern "C" void __fastcall RecomputeInventoryScroll(P s, void *, P canvas)
{
    invoke(gameEntry::restoreInventorySlider, s, canvas);
    P bag = *game<P *>(0x53f578);
    int step = at<int>(bag, 0x2fe),
        extra = *game<short *>(0x567d97) - (at<int>(s, 0x90) == 9 ? step : at<int>(bag, 0x302));
    short &first = *game<short *>(0x567d99);
    int &pages = at<int>(s, 0xfc), &page = at<int>(s, 0x100);
    pages = extra > 0 && step > 0 ? 1 + (extra + step - 1) / step : 0;
    page = pages ? std::min(first / step, pages - 1) : 0;
    first = short(step * page);
    at<int>(s, 0x104) = page * *game<int *>(0x564848) / std::max(1, pages - 1);
    invoke(gameEntry::inventoryScrollBounds, s);
    at<P>(s, 0x88) = at<P>(s, 0xf0);
    invoke(gameEntry::refreshInventorySlots, *game<P *>(0x53f578),
           int(at<int>(s, 0x90) == 5 || at<int>(s, 0x90) == 6 || at<int>(s, 0x94)));
    invoke(0x43ee6d, s, canvas);
}

extern "C" void __fastcall DrawDigitPanel(P s, void *)
{
    P sheet = at<P>(s, 0x4);
    int height = at<int>(sheet, 0xc) / 10;
    auto coords = game<const short *>(0x53d368);
    controlPaint::Paint paint(nullptr);
    puzzle::keyArtwork(paint.canvas);
    for (int n = 0; n < 5; ++n)
    {
        int top = (2 * n + (n == at<int>(s, 0x20))) * height;
        CopyCanvasRegion(paint.canvas, nullptr, at<int>(s, 0x28) + coords[n * 2],
                         at<int>(s, 0x2c) + coords[n * 2 + 1], sheet,
                         Region{0, top, at<int>(sheet, 0x8) - 1, top + height - 1});
    }
}

extern "C" void __fastcall InitializeSaveStamp(P s, void *)
{
    P screen = itemResources::screen();
    dispatch(s, 0xbc, (at<int>(screen, 0x8) - abs(at<int>(s, 0x1c) - at<int>(s, 0x14)) - 1) / 2,
             (at<int>(screen, 0xc) - abs(at<int>(s, 0x20) - at<int>(s, 0x18)) - 1) / 2);
    game<void(__cdecl *)(P, P)>(0x41f33f)(s, game<P>(0x53d408));
    auto control = [&](int id) { return gameUI::dialogItem(s, id); };
    auto label = [&](int id, const char *value) { dispatch(control(id), 0xc8, value, 0); };
    char text[201]{}, name[101]{};
    auto read = [](int id, char *out) { gameUI::getString(gameAbi::slot(gameSlot::resources), id, out, 100); };
    label(2008, game<char *>(0x567631));
    sprintf_s(text, game<const char *>(0x53d47c), *game<short *>(0x56773d));
    label(2015, text);
    SYSTEMTIME now;
    GetLocalTime(&now);
    at<unsigned short>(s, 0x101) = WORD(now.wYear - 1900);
    s[0x103] = BYTE(now.wMonth - 1);
    s[0x104] = BYTE(now.wDay);
    s[0x105] = BYTE(now.wHour);
    s[0x106] = BYTE(now.wMinute);
    s[0x107] = BYTE(now.wSecond);
    using Format = int(__cdecl *)(char *, P);
    game<Format>(0x41f1f0)(text, s + 0x101);
    label(2012, text);
    game<Format>(0x41f233)(text, s + 0x105);
    label(2013, text);
    if (*game<P>(0x567735))
    {
        int chapter = *game<WORD *>(0x567733);
        if (!chapter)
            read(19, text);
        else
        {
            text[0] = 0;
            if (game<P>(0x53f948)[chapter / 8] & (1 << (chapter % 8)))
                read(18, text);
            read(6000 + chapter, name);
            strcat_s(text, name);
        }
    }
    else
        read(5000 + *game<WORD *>(0x567730), text);
    label(2011, text);
    read(7000 + *game<P>(0x567691), name);
    label(2014, name);
    at<int>(control(2007), 0x88) = 143;
    invoke(0x46ca2f, at<P>(s, 0x108));
    dispatch(s, 0xac);
    dispatch(s, 0xa4);
    gameUI::setFocusCapture(gameAbi::slot(gameSlot::windows), s, 1);
    invoke(0x46c666, at<P>(s, 0x108));
    gameUI::setFocusCapture(gameAbi::slot(gameSlot::windows), 0, 0);
    dispatch(control(2002), 0xb4);
    P number = control(2023);
    invoke(0x4cfbcf, number);
    at<int>(number, 0x2c) |= 0x400000;
    at<int>(number, 0x88) = 3;
    sprintf_s(text, "%03d", invoke<int>(0x46c213, at<P>(s, 0x108)));
    invoke(0x4cfa2f, number, text, 1);
    dispatch(s, 0xac);
}

extern "C" void __fastcall StartExaminationVoice(P s, void *)
{
    at<int>(s, 0x24e) = 1;
    int &track = at<int>(s, 0x266);
    if (track < 0) return;
    // A failed open must not restore an uninitialized caption snapshot.
    const int requested = track;
    track = -1;
    char drive[_MAX_DRIVE], directory[_MAX_DIR], ext[_MAX_EXT]{}, stem[32], path[_MAX_PATH];
    if (_splitpath_s(reinterpret_cast<char *>(s + 0x109), drive, sizeof drive, directory, sizeof directory,
                     nullptr, 0, ext, sizeof ext))
        return;
    if (requested)
        sprintf_s(stem, "ExamW%d", requested);
    else
    {
        int id = atoi(ext + 1);
        if (id >= 182 && id <= 189)
            strcpy_s(ext, ".182");
        strcpy_s(stem, "ExamW");
    }
    if (_makepath_s(path, drive, directory, stem, ext))
        return;
    at<P>(s, 0x256) = invoke<P>(gameEntry::openGameArchive, gameAbi::slot(gameSlot::packReader), path, 0);
    if (!at<P>(s, 0x256)) return;
    track = requested;
    P captions = at<P>(gameAbi::slot(gameSlot::rootView), 0xc4);
    at<Region>(s, 0x297) = at<Region>(captions, 0x14);
    at<CaptionMode>(s, 0x2a7) = captionMode(captions);
    // PairedTriples stores the two RGB values consecutively.
    std::memcpy(s + 0x2a8, captions + 0x50, 6);
    invoke(0x44b3d4, s, path);
    captionMode(captions) = CaptionMode::inspection;
    invoke(0x49b864, captions, *game<unsigned *>(0x594058) & 0xffffff);
    invoke(0x49b7a4, captions, 0, 96, 0);
    const auto &box = at<Region>(s, 0x27f);
    if (box.width()>1 && box.height()>1)
        CaptionMove(captions, nullptr, box.left, box.top, box.width(), box.height());
    invoke(gameEntry::startVoiceCaption, captions, path, 0);
    at<int>(s, 0x252) = AttachNarration(gameAbi::slot(gameSlot::mixer), nullptr, at<P>(s, 0x256));
    if (at<int>(s, 0x252) >= 0)
    {
        StartCue(gameAbi::slot(gameSlot::mixer), nullptr, at<int>(s, 0x252));
        at<int>(s, 0x24e) = 0;
    }
}
} // namespace pageSetup
