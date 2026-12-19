extern "C" void __fastcall PressEntryKey(P self, void *, P control, int event) {
    using namespace views;
    if (event != 100) return;
    const int id = at<int>(control, 0x24);
    if (id == 1 || id == 2) return invoke(gameEntry::endDialog, self, 0);
    auto &done = *game<P>(0x5677f7);
    if (done || id < 2200 || id > 2211) return;
    auto &used = at<int>(self, 0x4db);
    auto text = reinterpret_cast<char *>(self + 0x4df);
    auto &stage = at<int>(self, 0x4f0);
    auto &code = at<char *>(self, 0x4f4);
    auto &displayed = at<int>(self, 0x4fc);
    const bool alternate = at<int>(self, 0x4ec) == 1;
    auto wait = game<void(__cdecl *)(int,int)>(gameEntry::waitPuzzleInput);
    auto accept = [&] {
        done = 1;
        invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
        wait(300, 2);
        invoke(gameEntry::playPatternCue, self, 12, 1);
        invoke(gameEntry::showGamePointer, puzzle::cursor());
        invoke(gameEntry::endDialog, self, 0);
    };
    auto indicator = [&](int offset, int glyph, bool error = false) {
        at<int>(self, offset) = glyph;
        self[offset+4] = 0;
        self[offset+5] = error ? 0 : 192;
        self[offset+6] = error ? 255 : 0;
    };
    invoke(gameEntry::playPatternCue, self, id - 2200, 0);
    if (id < 2210) {
        if (used < 12) text[used++] = char('0' + id - 2200);
        if (displayed < at<int>(self, 0x500)) {
            ++displayed;
            invoke(0x422d37, self);
        }
        if (alternate && !strcmp(text, game<char *>(0x53b008))) return accept();
        if (used != int(strlen(code))) return;
    }
    if (id != 2210) {
        P first = at<P>(self, 0x518), second = at<P>(self, 0x523);
        if (alternate) {
            if (!strcmp(text, game<char *>(0x53b004))) return accept();
        } else if (!strcmp(text, code)) {
            if (stage == 1) {
                indicator(0x51c, 'O');
                dispatch(first, 0xb4);
                stage = 2;
                code = at<char *>(self, 0x4f8);
            } else {
                dispatch(first, 0xa8, 1);
                indicator(0x51c, 'N');
                dispatch(first, 0xa4);
                indicator(0x527, '3');
                dispatch(second, 0xb4);
                done = 1;
                return;
            }
        } else if (stage == 2) {
            indicator(0x527, '4', true);
            dispatch(second, 0xb4);
            wait(2000, 1);
            dispatch(second, 0xa8, 1);
            at<int>(self, 0x527) = 0;
            dispatch(second, 0xa4);
        }
    }
    used = 0;
    memset(text, 0, 13);
    dispatch(at<P>(self, 0x514), 0xa8, 1);
    dispatch(at<P>(self, 0x514), 0xa4);
    displayed = 0;
}
