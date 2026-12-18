#pragma pack(push, 1)

class CdRomSettingsDialog : public Dialog {
    char reserved101[8];
    SettingsTabs* tabs;
public:
    void OnHelp() override;
    void OnLBDown(int x, int y) override;
    void Paint() override;
    void OnKeyDown(int key) override;
};

void CdRomSettingsDialog::OnLBDown(int x, int y)
{
    if (tabs->hitTest(x, y) >= 0) EndDialog(0);
}

void CdRomSettingsDialog::Paint()
{
    Dialog::Paint();
    tabs->draw();
}

void CdRomSettingsDialog::OnKeyDown(int key)
{
    if (key == 0x70) OnHelp();
    else Dialog::OnKeyDown(key);
}

class AdvancedPreferencesDialog : public Dialog {
    SettingsTabs* tabs;
public:
    void OnLBDown(int x, int y) override;
    void Paint() override;
    void OnKeyDown(int key) override;
};

void AdvancedPreferencesDialog::OnLBDown(int x, int y)
{
    if (tabs->hitTest(x, y) >= 0) EndDialog(0);
}

void AdvancedPreferencesDialog::Paint()
{
    Dialog::Paint();
    tabs->draw();
}

void AdvancedPreferencesDialog::OnKeyDown(int key)
{
    if (key == 0x70) OnHelp();
    else Dialog::OnKeyDown(key);
}

class VideoSettingsDialog : public Dialog {
    char reserved101[8];
    SettingsTabs* tabs;
public:
    void OnLBDown(int x, int y) override;
    void OnKeyDown(int key) override;
};

void VideoSettingsDialog::OnLBDown(int x, int y)
{
    if (tabs->hitTest(x, y) >= 0) EndDialog(0);
}

void VideoSettingsDialog::OnKeyDown(int key)
{
    if (key == 0x70) OnHelp();
    else Dialog::OnKeyDown(key);
}

class SaveGameDialog : public Dialog {
    char reserved101[7];
    SaveTable* table;
public:
    void OnHelp() override;
    void OnLBUp(int x, int y) override;
    void OnOwnerDraw(odstruct* row) override;
    void OnKeyDown(int key) override;
};

void SaveGameDialog::OnLBUp(int x, int y)
{
    Dialog::OnLBUp(x, y);
    table->release(x, y);
}

void SaveGameDialog::OnOwnerDraw(odstruct* row)
{
    table->drawRow(row);
}

void SaveGameDialog::OnKeyDown(int key)
{
    if (key == 0x70) OnHelp();
    else Dialog::OnKeyDown(key);
}

class KeyboardSettingsDialog : public Dialog {
    SettingsTabs* tabs;
public:
    void Paint() override;
    void OnKeyDown(int key) override;
};

void KeyboardSettingsDialog::Paint()
{
    Dialog::Paint();
    tabs->draw();
}

void KeyboardSettingsDialog::OnKeyDown(int key)
{
    if (key != 0x70) Dialog::OnKeyDown(key);
}

class ResumeGameDialog : public Dialog {
    SaveTable* table;
public:
    void OnHelp() override;
    void OnLBUp(int x, int y) override;
    void OnOwnerDraw(odstruct* row) override;
    void OnKeyDown(int key) override;
};

void ResumeGameDialog::OnLBUp(int x, int y)
{
    Dialog::OnLBUp(x, y);
    table->release(x, y);
}

void ResumeGameDialog::OnOwnerDraw(odstruct* row)
{
    table->drawRow(row);
}

void ResumeGameDialog::OnKeyDown(int key)
{
    if (key == 0x70) OnHelp();
    else Dialog::OnKeyDown(key);
}

class BasicPreferencesDialog : public Dialog {
    char reserved101[8];
    SettingsTabs* tabs;
public:
    void OnLBDown(int x, int y) override;
    void Paint() override;
    void OnKeyDown(int key) override;
};

void BasicPreferencesDialog::OnLBDown(int x, int y)
{
    if (tabs->hitTest(x, y) >= 0) EndDialog(0);
}

void BasicPreferencesDialog::Paint()
{
    Dialog::Paint();
    tabs->draw();
}

void BasicPreferencesDialog::OnKeyDown(int key)
{
    if (key == 0x70) OnHelp();
    else Dialog::OnKeyDown(key);
}

class AudioSettingsDialog : public Dialog {
    char reserved101[12];
    SettingsTabs* tabs;
public:
    void OnLBDown(int x, int y) override;
    void OnKeyDown(int key) override;
};

void AudioSettingsDialog::OnLBDown(int x, int y)
{
    if (tabs->hitTest(x, y) >= 0) EndDialog(0);
}

void AudioSettingsDialog::OnKeyDown(int key)
{
    if (key == 0x70) OnHelp();
    else Dialog::OnKeyDown(key);
}

class HintSystemDialog : public Dialog {
public:
    void OnHelp() override;
    void OnKeyDown(int key) override;
};

void HintSystemDialog::OnKeyDown(int key)
{
    if (key == 0x70) OnHelp();
    else Dialog::OnKeyDown(key);
}

class NewGameDialog : public Dialog {
public:
    void OnHelp() override;
    void OnKeyDown(int key) override;
};

void NewGameDialog::OnKeyDown(int key)
{
    if (key == 0x70) OnHelp();
    else Dialog::OnKeyDown(key);
}

class RetailHelpDialog : public Dialog {
    Window* contents;
public:
    void OnKeyDown(int key) override;
};

void RetailHelpDialog::OnKeyDown(int key)
{
    if (key == 0x26 || key == 0x28) contents->OnKeyDown(key);
    else Dialog::OnKeyDown(key);
}

void MsgBox::OnKeyDown(int key)
{
    if (key != 0x1b || GetDlgItem(2)) Dialog::OnKeyDown(key);
}
#pragma pack(pop)

void CdRomSettingsDialog::OnHelp()
{
    gameHelp->show(this, 742);
}

class ControlPanelWindow : public Window {
public:
    void OnHelp() override;
};

void ControlPanelWindow::OnHelp()
{
    gameHelp->show(this, 60);
    endPanelHelp(0);
}

void HintSystemDialog::OnHelp()
{
    gameHelp->show(this, 190);
}

class ConversationWindow : public Window {
public:
    void OnHelp() override;
};

void ConversationWindow::OnHelp()
{
    gameHelp->show(this, 150);
}

class TravelWindow : public Window {
public:
    void OnHelp() override;
};

void TravelWindow::OnHelp()
{
    gameHelp->show(this, 270);
}

class InventoryWindow : public Window {
public:
    void OnHelp() override;
};

void InventoryWindow::OnHelp()
{
    gameHelp->show(this, 110);
}

void SaveGameDialog::OnHelp()
{
    gameHelp->show(this, 160);
}

void ResumeGameDialog::OnHelp()
{
    gameHelp->show(this, 240);
}

class NotepadOverlay : public Window {
public:
    void OnHelp() override;
};

void NotepadOverlay::OnHelp()
{
    gameHelp->show(this, 390);
}

void NewGameDialog::OnHelp()
{
    gameHelp->show(this, 80);
}

class RoomNavigationWindow : public Window {
public:
    void OnHelp() override;
};

void RoomNavigationWindow::OnHelp()
{
    gameHelp->show(this, 90);
}

class ObjectInteractionDialog : public Window {
public:
    void OnHelp() override;
};

void ObjectInteractionDialog::OnHelp()
{
    gameHelp->show(this, 100);
}
