static_assert(sizeof(ControlColor) == 48);

extern "C" void setControlTint(Window* window, unsigned char red, unsigned char green, unsigned char blue)
{
    auto colors = window->GetControlColors();
    colors.slots[3] = {blue, green, red};
    window->SetControlColors(colors);
}

static __forceinline void styleListControl(Window* window)
{
    auto colors = window->GetControlColors();
    colors.slots[0] = {0, 0, 0};
    colors.slots[4] = {252, 148, 0};
    colors.slots[7] = colors.slots[12] = {255, 255, 255};
    colors.slots[11] = {0, 0, 192};
    window->SetControlColors(colors);
}

struct ControlPalette {
    Dialog* dialog;
    void applyList(Window*);
    void applyLight(Window*);
    void styleSecondaryList();
};

void ControlPalette::applyLight(Window* window)
{
    auto colors = window->GetControlColors();
    colors.slots[0] = colors.slots[1] = colors.slots[2] = colors.slots[11] = {188, 228, 252};
    colors.slots[4] = colors.slots[7] = colors.slots[12] = {8, 8, 8};
    window->SetControlColors(colors);
}

void ControlPalette::applyList(Window* window) { styleListControl(window); }
void ControlPalette::styleSecondaryList() { styleListControl(dialog->GetDlgItem(2002)); }
void Dialog::styleList() { styleListControl(GetDlgItem(2001)); }

void Dialog::styleCombo()
{
    auto combo = static_cast<ComboBox*>(GetDlgItem(2001));
    auto colors = combo->GetControlColors();
    colors.slots[0] = colors.slots[11] = {85, 107, 117};
    colors.slots[4] = {0, 0, 0};
    colors.slots[7] = {0, 255, 255};
    combo->SetControlColors(colors);
    styleListControl(combo->GetListBox());
}

void Dialog::darkenButton()
{
    auto button = GetDlgItem(2501);
    auto colors = button->GetControlColors();
    colors.slots[0] = colors.slots[1] = colors.slots[2] = {0, 0, 0};
    button->SetControlColors(colors);
}

struct ControlTint {
    int id, red, green, blue;
};

extern "C" void applyControlTints(Dialog* dialog, const ControlTint* tint)
{
    for (; tint->id != -1; ++tint)
        setControlTint(dialog->GetDlgItem(tint->id),
                       static_cast<unsigned char>(tint->red),
                       static_cast<unsigned char>(tint->green),
                       static_cast<unsigned char>(tint->blue));
}
