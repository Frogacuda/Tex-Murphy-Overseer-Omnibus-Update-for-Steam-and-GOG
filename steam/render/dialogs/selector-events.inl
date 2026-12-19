namespace selectorEvents {
using helpEvents::child;
using views::invoke;
using views::dispatch;
using raster::Region;

static bool contains(const Region &box, int x, int y)
{
    return box.left <= x && x <= box.right && box.top <= y && y <= box.bottom;
}

static P choice(P self, int index) { return self + 0x4db + index*32; }

extern "C" void __fastcall DrawSelectorChoice(P self, void *, P option)
{
    int index = at<int>(option, 0x1c) % 12;
    Region source = *game<Region *>(0x564408);
    if (source.left > source.right) std::swap(source.left, source.right);
    if (source.top > source.bottom) std::swap(source.top, source.bottom);
    boardPieces::translate(source, (index & 3)*140, (index >> 2)*139);
    const auto &box = at<Region>(option, 4);
    CopyCanvasRegion(at<P>(self, 0x101), nullptr, box.left, box.top, at<P>(option, 0), source);
    dispatch(self, 0xf0, box);
    invoke(0x427e69, self, option);
}

extern "C" void __fastcall InitSelectorPanel(P self, void *)
{
    invoke(gameEntry::startPatternDialog, self);
    if (P button = child(self, 2200)) {
        P canvas = at<P>(button, 0x8c);
        puzzle::keyArtwork(canvas);
        at<P>(canvas, 0x64) = at<P>(self, 0x196);
        char caption[41]{};
        invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), 76, caption, 40);
        unsigned char color[4]{84, 124, 168};
        PrintButtonCaption(button, nullptr, caption, color, -1, -1);
    }
    for (int i = 0; i < 3; ++i) at<P>(choice(self, i), 0) = at<P>(self, 0x139+8*i);
    invoke(0x427dd8, self);
    invoke(0x4283f3, self);
    invoke(0x428225, self);
    at<int>(self, 0x256) = 0;
}

extern "C" void __fastcall SubmitSelector(P self, void *, P control, int event)
{
    int id = at<int>(control, 0x24);
    if (id != 2200) {
        if ((id == 1 || id == 2) && event == 100) invoke(gameEntry::endDialog, self, 0);
        return;
    }
    int matched = 0;
    while (matched < 3 && at<int>(choice(self, matched), 0x1c) == at<int>(self, 0x540+4*matched))
        ++matched;
    if (matched == 3) {
        int &round = at<int>(self, 0x53c);
        invoke(0x42812c, self, round++);
        dispatch(self, 0xf4);
        if (round == 3) {
            *game<P>(0x5677f7) = 1;
            invoke(gameEntry::endDialog, self, 0);
        } else invoke(0x427dd8, self);
        return;
    }
    bool changed = false;
    for (int i = 0; i < 3; ++i) {
        P option = choice(self, i);
        if (!at<int>(option, 0x1c)) continue;
        at<int>(option, 0x1c) = 0;
        DrawSelectorChoice(self, nullptr, option);
        changed = true;
    }
    if (changed) invoke(gameEntry::playPatternCue, self, 0, 0);
    dispatch(self, 0xf4);
}

extern "C" void __fastcall HoverSelector(P self, void *, int x, int y)
{
    x -= at<int>(self, 0x14);
    y -= at<int>(self, 0x18);
    for (int i = 0; i < 3; ++i) {
        P option = choice(self, i);
        const auto &box = at<Region>(option, 4);
        if (contains(box, x, y)) return invoke(x-box.left >= 70 ? 0x427d02 : 0x427d6d, self, option);
    }
    if (self[0x53b]) {
        self[0x53b] = 0;
        invoke(0x4c7f95, puzzle::manager(), self, 0);
    }
}

extern "C" void __fastcall RefreshFiveEntries(P self, void *)
{
    invoke(gameEntry::startPatternDialog, self);
    for (int i = 0; i < 5; ++i) {
        P edit = child(self, 2350+i);
        at<int>(edit, 0x88) = 25;
        invoke(0x4cfa2f, edit, self+0x577+26*i, 1);
        invoke(0x457b7d, self, edit);
        dispatch(edit, 0xac);
    }
    dispatch(self, 0xac);
    for (int i = 0; i < 5; ++i) invoke(0x4c11eb, child(self, 2700+i));
    bool first = !(self[0x249] & 1);
    if (first) invoke(gameEntry::hidePointerView, puzzle::cursor(), 1);
    dispatch(self, 0xa4);
    invoke(0x45793e, self, at<int>(self, 0x601));
    invoke(0x457380, self, at<int>(self, 0x601));
    if (first) {
        invoke(gameEntry::speechInstructions, self, 96, 15, 1);
        self[0x249] |= 1;
        invoke(gameEntry::showGamePointer, puzzle::cursor());
    }
    if (invoke<int>(0x45813e, self)) *game<P>(0x5677f7) = 1;
}

extern "C" void __fastcall PickFiveEntry(P self, void *, int x, int y)
{
    int selection = -1;
    for (int i = 0; i < 5; ++i) {
        if (!contains(at<Region>(child(self, 2700+i), 0x14), x, y)) continue;
        selection = i;
        break;
    }
    if (selection == -1 && at<int>(self, 0x5f9) < 0) return;
    if (selection == at<int>(self, 0x5fd)) selection = -1;
    invoke(0x45793e, self, selection);
    invoke(0x457380, self, selection);
}

extern "C" void __fastcall LayoutMediaPrompt(P self, void *)
{
    dispatch(child(self, 0x834), 0xc8, self+0x101, 0);
    if (at<int>(self, 0x181)) return;
    P cancel = child(self, 2);
    int right = at<int>(cancel, 0x1c);
    dispatch(cancel, 0xd4);
    invoke(gameEntry::disableWindow, cancel);
    auto width = [](P p) { return abs(at<int>(p, 0x1c)-at<int>(p, 0x14))+1; };
    P button = child(self, 0xaca);
    dispatch(button, 0xbc, right-width(button)+1, at<int>(button, 0x18));
    P label = child(self, 0x835);
    dispatch(label, 0xbc, at<int>(self, 0x14)+(width(self)-width(label))/2, at<int>(label, 0x18));
}
}
