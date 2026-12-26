extern "C" int __fastcall MeasureStaticText(P self, void *, int width)
{
    if (width < 0) width = std::abs(at<int>(self, 0x1c) - at<int>(self, 0x14)) + 1;
    P canvas = gameView::windows().screen;
    int height = 0;
    P text = at<P>(self, 0x28);
    while (text) {
        unsigned char line[256]{};
        P next = views::invoke<P>(0x4ea0ed, self, text, line, width, canvas);
        if (!line[0]) break;
        height += at<P>(raster::state(canvas).smoothFont, 0)[9] + 1;
        if (next == text) break;
        text = next;
    }
    return height;
}

extern "C" void __fastcall TickCaptionButton(P self, void *, int timer)
{
    auto &busy = at<int>(self, 0x107);
    if (busy || timer != 0x154) return;
    busy = 1;
    P &cue = at<P>(self, 0x11b);
    if (cue && timeGetTime() - at<unsigned>(self, 0x10f) >= at<unsigned>(cue, 4)) {
        at<int>(self, 0x10b) = at<int>(cue, 12);
        at<gameAbi::Method<void, P, int>>(at<P>(self, 0), 0xc8)(self, cue + 20, 0);
        // A modal inspection can hide the room window. SetText only calls
        // Paint on visible windows, but the speech plane still needs this cue.
        if (display && display->page==Page::Inspection && !gameUI::isVisible(self))
            VoicePaint(self,nullptr,1);
        int index = ++at<int>(self, 0x113);
        cue = index < at<int>(self, 0x117) ? cue + at<int>(cue, 0) : nullptr;
    }
    int sound = at<int>(self, 0x123);
    if (sound >= 0) {
        int state = views::invoke<int>(0x4f2850, gameAbi::slot(gameSlot::mixer), sound);
        if (state == 0 || state == 3) views::invoke(gameEntry::clearVoiceCaption, self);
    }
    busy = 0;
}

extern "C" P __fastcall InitCheckbox(P self, void *, P label, int x, int y, int width,
                                    int, P parent, int id, unsigned flags)
{
    std::memset(self + 0x14, 0, 16);
    at<P>(self, 0) = game<P>(0x52a000);
    at<P>(self, 12) = nullptr;
    views::invoke(0x4bedc8, self, label, x, y, width, *game<int *>(0x55ea9c) + 3, parent, id, flags);
    at<P>(self, 0) = game<P>(0x52e7d0);
    at<int>(self, 0x84) = at<int>(self, 0x88) = at<int>(self, 0x8c) = 0;
    at<P>(self, 0x90) = views::invoke<P>(0x4c8264, gameAbi::slot(gameSlot::windows));
    gameUI::setRestore(self);
    return self;
}

extern "C" void __fastcall ReleaseCheckbox(P self, void *, int x, int y)
{
    if (!at<int>(self, 0x8c) || !gameUI::isVisible(self) || (self[0x2c] & 8)) return;
    at<gameAbi::Method<void, int, int>>(at<P>(self, 0), 0x5c)(self, x, y);
    at<int>(self, 0x8c) = 0;
    gameUI::dropCapture(self);
    int &checked = at<int>(self, 0x84);
    if (at<int>(self, 0x88)) checked = !checked;
    views::invoke(0x4d7a36, self);
    P parent = at<P>(self, 0x30);
    at<gameAbi::Method<void, P, int>>(at<P>(parent, 0), 0x18)(parent, self, checked ? 200 : 201);
}

extern "C" void __fastcall ListProfiles(P self, void *, P list, P combo)
{
    auto change = game<int(__cdecl *)(P)>(0x51a5f0);
    if (change(game<P>(0x53e978))) return;
    WIN32_FIND_DATAA file{};
    HANDLE search = FindFirstFileA(game<char *>(0x540748), &file);
    if (search != INVALID_HANDLE_VALUE) {
        do {
            unsigned char profile[256]{};
            if (views::invoke<int>(0x491972, self, file.cFileName, profile, 0)) continue;
            if (list) views::invoke<int>(gameEntry::addListRow, list, profile + 1, 0);
            if (combo) views::invoke<int>(0x4e07cb, combo, profile + 1, 0);
        } while (FindNextFileA(search, &file));
        FindClose(search);
    }
    change(game<P>(0x540750));
}

extern "C" void __fastcall SnapPanelPiece(P self, void *)
{
    P piece = at<P>(self, 0x544);
    if (!piece || (piece[0x21] != 2 && piece[0x21] != 6)) return;
    int dx = at<int>(piece, 0x18) - at<int>(piece, 8);
    int dy = at<int>(piece, 0x1c) - at<int>(piece, 12);
    int tolerance = at<int>(self, 0x115);
    if (std::abs(dx) > tolerance || std::abs(dy) > tolerance) return;
    at<gameAbi::Method<void, int, int>>(at<P>(self, 0), 0x5c)(
        self, at<int>(self, 0x10d) + dx, at<int>(self, 0x111) + dy);
    if (*game<int *>(0x53aaf8)) views::invoke(0x418e07, self, at<P>(self, 0x544));
}

extern "C" void __fastcall CheckBoardCode(P self, void *)
{
    int &selected = at<int>(self, 0x123b);
    if (unsigned(selected) >= 8) return;
    auto typed = reinterpret_cast<char *>(self + 0x123f);
    if (std::strcmp(reinterpret_cast<char *>(self + 0x1261),typed) &&
        !translation::answer(500+selected,nullptr,typed)) return;
    self[0x122b + selected] = 1;
    views::invoke(gameEntry::updateAtmButtons, self, 1);
    views::invoke(0x418716, self);
    views::invoke(0x418773, self);
    game<void(__cdecl *)(int)>(0x40e71f)(0x28f + 2 * selected);
    selected = -1;
    for (int i = 0; i < 8; ++i) if (self[0x122b + i] != 1) return;
    *game<unsigned char *>(0x5677f7) = 1;
    gameUI::endDialog(self, 0);
}
