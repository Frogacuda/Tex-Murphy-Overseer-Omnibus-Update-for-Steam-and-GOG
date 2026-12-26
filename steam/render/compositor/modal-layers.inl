// Only full menu pages take over a conversation. Choice boxes, subtitles
// and the pull-down panel remain overlays on the held picture.
METHOD FilmMenuModal(P dialog)
try
{
    controls::MenuPause pauseRoom;
    auto d = display.get();
    auto run = game<gameAbi::Method<int>>(gameEntry::runModalDialog);
    if (!d || d->menu || (!d->movie.active && d->held.empty()))
        return run(dialog);

    P manager = gameAbi::slot(gameSlot::windows);
    P cursor = manager ? gameView::windows(manager).cursor : nullptr;
    auto hide = [&] {
        if (!cursor || at<int>(cursor, 0x38) != 0x82 || at<int>(cursor, 0x34) != 1)
            return false;
        game<gameAbi::Method<void, int>>(gameEntry::hidePointerView)(cursor, 1);
        return true;
    };
    auto show = [&] { game<void(__fastcall *)(P)>(gameEntry::showGamePointer)(cursor); };
    std::vector<Pixel> saved;
    bool visible = hide();
    bool isolated = d->enterFilmMenu(saved);
    if (visible) show();
    int result = run(dialog);
    if (isolated && display.get() == d)
    {
        visible = hide();
        d->leaveFilmMenu(saved);
        if (visible) show();
        d->paintUI(true);
    }
    return result;
}
OV_FAILURE(0)
METHOD ExamineModal(P dialog)
try
{
    auto owner = display.get();
    auto run=game<gameAbi::Method<int>>(gameEntry::runModalDialog);
    if (!owner || owner->page==Page::Board || at<int>(dialog,0x25e) || !at<int>(dialog,0x26e))
        return run(dialog);
    PageScope scope(*owner,Page::Inspection);
    return run(dialog);
}
OV_FAILURE(0)
