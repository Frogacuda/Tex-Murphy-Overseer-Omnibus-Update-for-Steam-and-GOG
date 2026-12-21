extern "C" void __fastcall FillHelpHistory(P self, void *)
{
    using views::invoke;
    P list = invoke<P>(gameEntry::dialogItem, self, 0x805);
    at<P>(self, 0x101) = list;
    P history = gameAbi::slot(gameSlot::helpHistory);
    int count = at<int>(history, 0x2f7);
    for (int i = 0; i < count; ++i) {
        int id = invoke<int>(0x4218d9, history, i);
        char label[256] = {};
        invoke<int>(0x42162f, history, id, label);
        char *context = nullptr;
        strtok_s(label, "|", &context);
        int row = invoke<int>(gameEntry::addListRow, list, label, 0);
        invoke(0x4e5322, list, row, id);
    }
    int row = at<int>(history, 0x2f3);
    if (row >= 0 && row < invoke<int>(0x4e54fe, list)) {
        at<int>(self, 0x109) = row;
        invoke(gameEntry::chooseRow, list, row);
        at<int>(self, 0x105) = invoke<int>(0x4e5370, list, row);
    }
}

extern "C" void __fastcall HandleHelpHistory(P self, void *, P sender, int event)
{
    using views::invoke;
    P list = at<P>(self, 0x101);
    switch (at<int>(sender, 0x24)) {
    case 2:
        invoke(gameEntry::endDialog, self, -1);
        break;
    case 0x805:
    case 0x806: {
        int row = invoke<int>(gameEntry::currentSelection, list);
        if (row < 0 || row >= invoke<int>(0x4e54fe, list)) return;
        at<int>(self, 0x109) = row;
        at<int>(self, 0x105) = invoke<int>(0x4e5370, list, row);
        if (at<int>(sender, 0x24) == 0x806 || event == 502)
            invoke(gameEntry::endDialog, self, at<int>(self, 0x105));
        break;
    }
    case 0x807: {
        at<int>(self, 0x109) = at<int>(self, 0x105) = -1;
        P history = gameAbi::slot(gameSlot::helpHistory);
        at<int>(history, 0x2f7) = 0;
        at<int>(history, 0x2f3) = -1;
        invoke(0x4e551d, list, 1);
        break;
    }
    }
}

extern "C" void __fastcall CaptureSceneBackdrop(P self, void *)
{
    P manager = puzzle::manager();
    P canvas = views::invoke<P>(gameEntry::beginWindowPaint, manager, P{});
    P &backdrop = at<P>(self, 0x21e);
    if (backdrop) {
        BlitCanvas(backdrop, nullptr, 0, 0, canvas);
    } else {
        P screen = at<P>(manager, 0x1c);
        int w = at<int>(screen, 8), h = at<int>(screen, 12);
        raster::Region area{w < 0 ? w : 0, h < 0 ? h : 0, w > 0 ? w : 0, h > 0 ? h : 0};
        backdrop = views::invoke<P>(gameEntry::extractCanvasRegion, canvas, area);
    }
    views::invoke(gameEntry::finishWindowPaint, manager);
}
