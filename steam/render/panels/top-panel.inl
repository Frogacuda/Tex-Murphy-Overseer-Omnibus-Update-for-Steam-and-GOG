static P createStripButton(P self, P entry)
{
    int points[8];
    for (int j = 0; j < 8; ++j) points[j] = entry[10 + j];
    P button = views::allocate(0xa5);
    if (!button) return nullptr;
    InitStripButton(button, nullptr, self, entry[0], at<short>(entry, 1), at<short>(entry, 3),
                    at<P>(entry, 5), entry[9], reinterpret_cast<P>(points));
    return button;
}

extern "C" P __fastcall InitTopPanel(P self, void *, P parent)
{
    InitDockPane(self, nullptr, parent, 4, game<P>(0x53930c), -1, -1, 0);
    at<P>(self, 0) = game<P>(0x52a2c8);
    // The responsive canvas varies in width. Height selects the authored layout.
    bool large = at<int>(at<P>(puzzle::manager(), 0x1c), 12) == 600;
    static const int smallShape[] = {0, 0, 500, 0, 392, 109, 110, 108};
    static const int largeShape[] = {0, 0, 625, 0, 490, 135, 135, 135};
    P shape = views::allocate(0x50);
    if (shape) {
        views::invoke(0x447050, shape, large ? largeShape : smallShape);
        views::invoke(0x447304, shape, at<int>(self, 0x14), at<int>(self, 0x18));
    }
    at<P>(self, 0xec) = shape;
    P entry = game<P>(large ? 0x539158 : 0x5390a0);
    P &last = at<P>(self, 0xf0);
    last = nullptr;
    for (int i = 0; i < 10; ++i, entry += 18) {
        P button = createStripButton(self, entry);
        if (entry[0] == 9) last = button;
    }
    at<int>(self, 0xe8) = 0;
    if (last) {
        views::dispatch(last, 0xd4);
        views::invoke(gameEntry::disableWindow, last);
    }
    return self;
}
