namespace puzzle
{
static P boardImage(P self, unsigned archive, unsigned member)
{
    P image = game<P(__cdecl *)(P,P)>(gameEntry::loadPanelArt)(game<P>(archive), game<P>(member));
    if (!image) self[0x120a] = 1;
    return image;
}
static void label(P target, int id, int capacity)
{
    views::invoke<char *>(gameEntry::getString, gameAbi::slot(gameSlot::resources), id, target, capacity);
}
}

extern "C" P __fastcall InitDominoPanel(P self, void *)
{
    puzzle::initBoard(self, 1, 0x52bf28);
    memset(self + 0x120b, 0, 20);
    if (self[0x120a]) return self;
    P image = at<P>(self, 0x120b) = puzzle::boardImage(self, 0x53d530, 0x53d520);
    if (image) {
        at<int>(self, 0x1217) = at<int>(image, 8) - 1;
        at<int>(self, 0x121b) = at<int>(image, 12) / 2 - 1;
    }
    return self;
}

extern "C" P __fastcall InitTemplePanel(P self, void *)
{
    puzzle::initBoard(self, 4, 0x52e0c8);
    P image = puzzle::boardImage(self, 0x54108c, 0x541080);
    if (!image) return self;
    for (unsigned off : {0x101, 0x105})
        views::invoke(gameEntry::blitCanvas, at<P>(self, off), 460, 147, image);
    int mask = at<int>(self, 0x120b) = *at<int *>(self, 0x10b4);
    if (mask == 0x3ff) *game<P>(0x5677f7) = 1;
    for (int i = 0; i < 10; ++i)
        if (mask & (1 << i)) views::invoke(0x49cd89, self, i, 0);
    puzzle::dispose(image);
    return self;
}

extern "C" P __fastcall InitPhrasePanel(P self, void *)
{
    puzzle::initPattern(self, 14, 0x52dd30);
    at<int>(self, 0x4db) = 0;
    self[0x5db] = 0;
    P line = self + 0x4df;
    memset(line, ' ', 106);
    int &last = at<int>(self, 0x5b3);
    last = -1;
    // Five space-padded cells share one terminator after the last valid line.
    for (int i = 0; i < 5; ++i, line += 21) {
        puzzle::label(line, 630 + i, 21);
        if (!memcmp(line, "Invalid", 7)) break;
        int length = 0;
        while (length < 21 && line[length]) ++length;
        at<int>(self, 0x5c3 + i * 4) = length;
        if (length < 21) line[length] = ' ';
        last = i;
    }
    *line = 0;
    memset(self + 0x5b7, 0, 12);
    at<int>(self, 0x5d7) = 1;
    at<P>(self, 0x19a) = *game<P *>(0x53e864);
    return self;
}

extern "C" P __fastcall InitTravelPanel(P self, void *)
{
    puzzle::initPattern(self, 17, 0x52b2d0);
    puzzle::label(self + 0x54c, 74, 10);
    puzzle::label(self + 0x556, 75, 10);
    for (int i = 0; i < 3; ++i) {
        P item = self + 0x4db + 32 * i;
        int left = game<short *>(0x53b418)[i];
        at<int>(item, 0) = 0;
        at<RECT>(item, 4) = {left, 170, left + 139, 308};
        at<POINT>(item, 20) = {game<short *>(0x53b408)[i], 329};
        at<int>(item, 28) = 0;
    }
    puzzle::frames(self, 0x53b42c, 0x53b420, 1);
    self[0x53b] = 0;
    return self;
}

extern "C" P __fastcall InitCluePanel(P self, void *, int index, int mode)
{
    puzzle::initPattern(self, 9, 0x52c148);
    memset(self + 0xca0, 0, 16);
    at<int>(self, 0xc83) = index;
    at<int>(self, 0xc87) = mode;
    if (unsigned(index) >= 7) self[0x4da] = 1;
    if (self[0x4da]) return self;
    at<P>(at<P>(self, 0x101), 0x64) = at<P>(self, 0x196);
    at<int>(self, 0xc8b) = at<int>(self, 0xc93) = at<int>(self, 0xce5) = 0;
    const int *entry = game<int *>(0x53d8a8) + 2 * index;
    at<int>(self, 0xc97) = entry[1];
    if (entry[1] != -1) views::invoke(0x455375, self);
    if (entry[0] >= 0) puzzle::label(self + 0xcbc, entry[0], 20);
    self[0xc9f] = entry[0] >= 0;
    memset(self + 0xcd0, 0, 21);
    memset(self + 0xcb0, 0, 12);
    at<int>(self, 0xce9) = -1;
    return self;
}
