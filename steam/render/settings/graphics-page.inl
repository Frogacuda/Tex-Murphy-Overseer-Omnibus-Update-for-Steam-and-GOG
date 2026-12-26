METHOD BasicInit(P dialog)
try
{
    InfoInit(dialog);
    basicValues(dialog);
    return 0;
}
OV_FAILURE(0)
METHOD BasicDefaults(P dialog)
try
{
    auto defaults = gameAbi::slot(gameSlot::defaults);
    for (unsigned offset : {0x169u, 0x16du, 0x175u})
    {
        auto value = at<int>(defaults, offset);
        if (value >= 0 && value <= (offset == 0x175 ? 2 : 1))
            at<int>(config(), offset) = value;
    }
    menu.draft.resetBasic();
    basicValues(dialog);
    return 0;
}
OV_FAILURE(0)
METHOD AdvancedInit(P dialog)
try
{
    InfoInit(dialog);
    advancedValues(dialog);
    return 0;
}
OV_FAILURE(0)
METHOD AdvancedCommand(P dialog, void *, P sender, int)
try
{
    int id = at<int>(sender, 0x24);
    auto &p = menu.draft;
    if (id == 1 || id == 2 || id == 2777)
    {
        if (id != 2777)
            MenuFinish(at<P>(dialog, 0x101), nullptr, id == 2);
        gameUI::endDialog(dialog, 0);
    }
    else if (id == 9)
        AdvancedHelp(dialog);
    else if (id == 2048)
    {
        p.resetAdvanced();
        advancedValues(dialog);
    }
    else if (id == 2400 || id == 2401)
    {
        p.surround = id == 2401;
        checkedItem(dialog, 2400, !p.surround, true);
        checkedItem(dialog, 2401, p.surround, true);
    }
    else if (id == 2767 || id == 2768)
    {
        p.warp = id == 2767;
        hardwareOptions(dialog);
    }
    else
    {
        if (p.warp && (id == 2772 || id == 2773))
        {
            hardwareOptions(dialog);
            return 0;
        }
        if (id == 2771)
        {
            p.setTrilinear(sender[0x84] != 0);
            if (!p.trilinear) checkedItem(dialog, 2773, false);
        }
        else if (id == 2773)
        {
            p.setAnisotropy(sender[0x84] != 0);
            if (p.aniso) checkedItem(dialog, 2771, true);
        }
        else if (id == 2772) p.msaa = sender[0x84] != 0;
    }
    return 0;
}
OV_FAILURE(0)
