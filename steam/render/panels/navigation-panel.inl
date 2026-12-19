extern "C" void __fastcall ChooseCodeDigit(P self, void *, P widget, int event)
{
    int id = at<int>(widget, 0x24);
    if (id == 1 || id == 2) {
        if (event == 100) views::invoke(gameEntry::endDialog, self, 0);
        return;
    }
    if (event != 101) return;
    P digits = self + 0x4db;
    int &selected = at<int>(self, 0x4eb);
    if (id >= 2200 && id <= 2209 && unsigned(selected) < 8) {
        digits[selected] = static_cast<unsigned char>('0' + id - 2200);
        views::invoke(0x478d3a, self);
        if (!std::memcmp(digits, self + 0x111, 8)) {
            *game<P>(0x5677f7) = 1;
            views::invoke(gameEntry::endDialog, self, 0);
        }
    } else if (id >= 2210 && id <= 2217) {
        for (int i = 0; i < 8; ++i) if (digits[i] == 0xff) digits[i] = 0xfe;
        selected = id - 2210;
        digits[selected] = 0xff;
        views::invoke(0x478d3a, self);
    }
}

namespace navigationPanel
{
static bool highResolution()
{
    return at<int>(at<P>(puzzle::manager(), 0x1c), 12) == 600;
}
}

extern "C" P __fastcall InitNavigationPanel(P self, void *, P parent)
{
    using views::invoke;
    invoke(0x403f80, self, parent, 0, game<P>(0x5401b8), -1, -1, 0);
    std::memset(self + 0x124, 0, 40);
    at<P>(self, 0) = game<P>(0x52d478);
    bool high = navigationPanel::highResolution();
    P record = game<P>(high ? 0x53ff80 : 0x53fe80);
    P shape = views::allocate(0x50);
    at<P>(self, 0x11c) = shape ? invoke<P>(0x4470ac, shape, game<P>(high ? 0x540070 : 0x53ff70)) : nullptr;
    for (int i = 0; i < 13; ++i, record += 18) {
        int points[8];
        for (int j = 0; j < 8; ++j) points[j] = record[10+j];
        P button = views::allocate(0xa5);
        at<P>(self, 0xe8 + i*4) = button ? invoke<P>(0x468edd, button, self, int(record[0]),
            int(at<short>(record, 1)), int(at<short>(record, 3)), at<P>(record, 5), int(record[9]), points) : nullptr;
    }
    at<int>(self, 0x120) = 0;
    return self;
}

extern "C" void __fastcall PositionNavigationPanel(P self, void *)
{
    int x = at<int>(self, 0x14), y = at<int>(self, 0x18);
    views::invoke(0x447304, at<P>(self, 0x11c), x, y);
    bool high = navigationPanel::highResolution();
    auto r = *game<raster::Region *>(high ? 0x5671e8 : 0x5671f8);
    at<raster::Region>(self, 0x124) = {r.left + x, r.top + y, r.right + x, r.bottom + y};
    std::memcpy(self + 0x134, game<P>(high ? 0x5671e0 : 0x5671d8), 8);
    std::memcpy(self + 0x13c, game<P>(high ? 0x567208 : 0x567210), 8);
    at<int>(self, 0x134) += x;
    at<int>(self, 0x138) += y;
    views::invoke(gameEntry::dropCapture, self);
}

extern "C" void __fastcall BeginNavigationDrag(P self, void *, int x, int y)
{
    using views::invoke;
    if (at<int>(self, 0x90) == 3) {
        invoke(gameEntry::resumePanelTransition, self, 1, 1);
        return;
    }
    auto bounds = at<raster::Region>(self, 0x124);
    if (!buttonInput::inside(bounds, x, y)) return;
    invoke(gameEntry::takeCapture, self, 0);
    invoke(gameEntry::hidePointerView, actionIcons::mouse(), 1);
    invoke(0x4d4eb4, actionIcons::mouse(), bounds);
    at<int>(self, 0x144) = x;
    at<int>(self, 0x148) = y;
    at<int>(self, 0x120) = 1;
}

extern "C" int __fastcall HoverNavigation(P self, void *, int x, int y)
{
    using views::invoke;
    if ((self[0x2c] & 8) || *game<int *>(0x53c7b8)) return 0;
    int state = at<int>(self, 0x90);
    int hit = (state == 5 || state == 6) ? invoke<int>(0x4473f1, at<P>(self, 0x11c), x, y)
        : buttonInput::inside(at<raster::Region>(self, 0xa0), x, y);
    if (state == 2 && hit && !(self[0x8c] & 128)) invoke(0x4070c3, self);
    if (state == 3 && !hit) invoke(0x407210, self, 1);
    if (hit && !at<int>(self, 0x98)) {
        invoke(gameEntry::setCursor, puzzle::manager(), 5);
        at<int>(gameAbi::slot(gameSlot::rootView), 0xa4) = 0xabcd;
    }
    at<int>(self, 0x98) = hit;
    return hit;
}

namespace controls
{
float pointerSpeed()
{
    unsigned char keys[64]{};
    NavBindings(game<P>(gameSlot::profile), nullptr, keys);
    float speed = GetAsyncKeyState(keys[14]) ? 2.f : 1.f;
    if (GetAsyncKeyState(keys[12])) speed = 1.5f;
    if (GetAsyncKeyState(keys[15])) speed = .25f;
    return speed;
}

enum class Direction { None, Forward, Back, Left, Right, Up, Down, PitchUp, PitchDown, YawLeft, YawRight };

constexpr Direction panelDirection(int command)
{
    using D = Direction;
    constexpr D directions[] = {D::PitchUp, D::None, D::PitchDown, D::None, D::Up, D::None,
        D::Down, D::Left, D::Right, D::Forward, D::YawRight, D::Back, D::YawLeft};
    return unsigned(command) < 13 ? directions[command] : D::None;
}

// The rate setters apply the walk preset, speed limits and centering rules.
// A tap lasts one room tick. Holding the panel control runs until release.
void moveScene(P scene, Direction direction, float speed, bool singleTick)
{
    using D = Direction;
    using views::invoke;
    switch (direction) {
    case D::Forward:   viewMotion::MoveForward(scene, nullptr, speed); break;
    case D::Back:      viewMotion::MoveForward(scene, nullptr, -speed); break;
    case D::Left:      viewMotion::MoveSideways(scene, nullptr, -speed); break;
    case D::Right:     viewMotion::MoveSideways(scene, nullptr, speed); break;
    case D::Up:        viewMotion::ChangeHeight(scene, nullptr, speed); break;
    case D::Down:      viewMotion::ChangeHeight(scene, nullptr, -speed); break;
    case D::PitchUp:   viewMotion::PitchView(scene, nullptr, speed); break;
    case D::PitchDown: viewMotion::PitchView(scene, nullptr, -speed); break;
    case D::YawLeft:   viewMotion::TurnView(scene, nullptr, speed); break;
    case D::YawRight:  viewMotion::TurnView(scene, nullptr, -speed); break;
    default: return;
    }
    if (singleTick) at<int>(scene, 0x994) = 1;
}
}

extern "C" void __fastcall ClickNavigationPanel(P self, void *, P widget, int event)
{
    using views::invoke;
    int id = at<int>(widget, 0x24);
    int &pending = at<int>(self, 0x14c);
    int &command = at<int>(self, 0x150);
    P motion = gameAbi::slot(gameSlot::scene);
    if (event == 101) {
        pending = 0;
        command = id;
        if (id == 1 || id == 5) (id == 1 ? viewMotion::CenterPitch : viewMotion::CenterHeight)(motion, nullptr);
        else if (unsigned(id) < 13 && id != 3) {
            pending = 1;
            invoke(0x4c80db, puzzle::manager(), 80, 80, self);
        }
        return;
    }
    if (event != 102) return;
    if (id == 3) {
        int x{}, y{};
        invoke(gameEntry::readCursorPosition, actionIcons::mouse(), &x, &y);
        if (at<gameAbi::Method<int, int, int>>(at<P>(widget, 0), 0x60)(widget, x, y))
            invoke(gameEntry::foldPane, self, 1);
        return;
    }
    if (!pending) {
        viewMotion::StopViewMotion(motion, nullptr);
        return;
    }
    pending = 0;
    invoke(gameEntry::killTimer, puzzle::manager(), 80, self);
    const auto direction = controls::panelDirection(command);
    if (direction == controls::Direction::None) viewMotion::StopViewMotion(motion, nullptr);
    else controls::moveScene(motion, direction, controls::pointerSpeed(), true);
}
