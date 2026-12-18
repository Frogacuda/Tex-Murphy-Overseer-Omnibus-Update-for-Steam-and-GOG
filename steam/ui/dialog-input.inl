struct KeyDialog : Window {
    void defaultKey(int);
    void OnKey(int);
    void passKey(int);
};

void KeyDialog::OnKey(int key)
{
    bool page = key == 0x21 || key == 0x22;
    bool arrow = key == 0x26 || key == 0x28;
    if (page || arrow)
        reinterpret_cast<DialogAction*>(this)->find(0x804)->OnKeyDown(key);
    else
        defaultKey(key);
}

void KeyDialog::passKey(int key)
{
    screenService->poll(key);
    if (key == 0x70) OnHelp();
    else if (commandTarget()) commandTarget()->OnKeyDown(key);
}

void ComboBox::OnChar(int key)
{
    if (key == 13) return;
    if (key == 0x28) {
        list->enableList();
        list->revealList();
    } else {
        commandTarget()->OnChar(key);
    }
}

extern "C" void (__stdcall* delayButton)(unsigned);

void Button::AutoChoose()
{
    centerMouse();
    Draw(4);
    delayButton(200);
    Draw(2);
    commandTarget()->OnCommand(this, 100);
}

Window* WinMan::MouseWindow(int x, int y)
{
    if (!focusCapture) return InWindow(root, x, y);
    Window* child = InWindow(windowManager->focusCapture, x, y);
    return child ? child : focusCapture;
}

struct MousePanel : Window {
    int enabled, pressed;
    void Handle(int, int);
    void Up(int, int);
    unsigned char gap[0xa0 - 0x8c], flags;
};

void MousePanel::Handle(int x, int y)
{
    if (pressed && !OnHitTest(x, y)) OnLBUp(x, y);
    else if (!pressed && windowManager->pointer()->pressed(0, 1)) OnLBDown(x, y);
}

void MousePanel::Up(int x, int y)
{
    if (!enabled || (flags & 1) || !pressed) return;
    ReleaseFocus();
    reinterpret_cast<OwnerControl*>(this)->draw(2);
    if (OnHitTest(x, y)) commandTarget()->OnCommand(this, 100);
}

#pragma pack(push, 1)
struct FlashTimer {
    char prefix[0x5bf];
    unsigned phase;
    void tick(int);
    void update(int);
};
struct MenuActivity {
    char prefix[0xa8];
    int visible;
    void clearIfInactive();
};
struct SettingsPanel {
    char prefix[0x4db];
    unsigned char values[5];
    void Update(unsigned char*, int);
};
struct RowEditor {
    char prefix[0x9c];
    int length;
    void setEntry(char*, unsigned char);
};
struct EditRows {
    char prefix[0x4f5];
    char labels[5][26];
    void fill();
};
#pragma pack(pop)

void FlashTimer::tick(int id)
{
    if (!id) {
        phase ^= 1;
        update(-1);
    } else if (id == 0xe7) {
        windowManager->kill(reinterpret_cast<Window*>(this), id);
    }
}

void MenuActivity::clearIfInactive()
{
    if (sessionRunning && !reinterpret_cast<unsigned char*>(pointState)[5] && pointState[0]) return;
    if (visible) {
        reinterpret_cast<ScreenService*>(this)->show(0);
        visible = 0;
    }
}

void SettingsPanel::Update(unsigned char* next, int)
{
    for (int i = 0; i < 5; ++i) {
        if (values[i] == next[i]) continue;
        values[i] = next[i];
        reinterpret_cast<DialogAction*>(this)->find(0x898 + i)->Paint();
    }
}

void EditRows::fill()
{
    for (int i = 0; i < 5; ++i) {
        auto* child = reinterpret_cast<DialogAction*>(this)->find(0x92e + i);
        auto* row = reinterpret_cast<RowEditor*>(child);
        row->length = 0;
        row->setEntry(labels[i], 1);
    }
}

int FocusPanel::activateSelf()
{
    setup();
    windowManager->pointer()->hideOnce(1);
    auto* window = reinterpret_cast<Window*>(this);
    window->Show();
    windowManager->pointer()->showOnce();
    windowManager->capturePanel(window, 1);
    return window->SetFocus();
}

void PuzzleDialog::repeatMouse(int timer)
{
    tick(timer);
    if (timer || !reinterpret_cast<unsigned char*>(this)[0x53b]) return;
    if (!windowManager->pointer()->pressed(0, 1)) return;
    int x, y;
    windowManager->pointer()->position(&x, &y);
    OnLBDown(x, y);
}
