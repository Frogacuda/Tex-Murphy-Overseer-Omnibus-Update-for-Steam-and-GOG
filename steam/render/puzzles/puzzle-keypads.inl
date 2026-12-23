extern "C" void __fastcall PressPinKey(P self, void *, int key)
{
    using views::invoke;
    P &focus = at<P>(self, 0x51c);
    auto click = [self](P widget) {
        at<gameAbi::Method<void, P, int>>(at<P>(self, 0), 0x18)(self, widget, 100);
    };
    invoke(gameEntry::setFocusCapture, puzzle::manager(), P{}, 0);
    switch (key) {
    case VK_SPACE: {
        int x{}, y{};
        invoke(gameEntry::readCursorPosition, actionIcons::mouse(), &x, &y);
        if (focus && buttonInput::inside(at<raster::Region>(focus, 0x14), x, y)) click(focus);
        break;
    }
    case VK_RETURN: click(invoke<P>(gameEntry::dialogItem, self, 2211)); break;
    case VK_ESCAPE: invoke(gameEntry::endDialog, self, 0); break;
    case VK_TAB:
        if (focus) at<gameAbi::Method<void>>(at<P>(focus, 0), 0xac)(focus);
        invoke(0x4c48f5, self, key);
        focus = at<P>(puzzle::manager(), 8);
        if (focus && at<P>(focus, 0x30) == self) {
            auto r = at<raster::Region>(focus, 0x14);
            invoke(gameEntry::positionGamePointer, actionIcons::mouse(), r.left + (std::abs(r.right-r.left)+1)/2,
                   r.top + (std::abs(r.bottom-r.top)+1)/2);
        }
        break;
    default:
        if (key >= '0' && key <= '9') invoke(0x4c48f5, self, key);
    }
    invoke(0x440bb1, self, key);
    invoke(gameEntry::setFocusCapture, puzzle::manager(), self, 1);
    at<gameAbi::Method<void>>(at<P>(self, 0), 0xac)(self);
}

extern "C" void __fastcall PressLetterKey(P self, void *, int key)
{
    using views::invoke;
    int &index = at<int>(self, 0x4e9);
    auto redraw = [self]() {
        views::invoke(0x4797c5, self, 1);
        views::invoke(0x47951f, self, -1);
    };
    auto input = reinterpret_cast<char *>(self + 0x4db);
    auto answer = reinterpret_cast<char *>(self + 0x111);
    if (game<int(__cdecl *)(int)>(0x519110)(key) || key == ' ') {
        if (unsigned(index) >= 5) index = 0;
        input[index] = char(key >= 'a' && key <= 'z' ? key - 32 : key);
        P widget = invoke<P>(gameEntry::dialogItem, self, 2200 + index);
        at<gameAbi::Method<void>>(at<P>(widget, 0), 0xb4)(widget);
        if (translation::answer(510, answer, input)) {
            *game<P>(0x5677f7) = 1;
            invoke(gameEntry::endDialog, self, 0);
        }
        if (++index > 4) index = 0;
        redraw();
    }
    if (key == VK_TAB && at<P>(puzzle::manager(), 8) == self) {
        P widget = invoke<P>(gameEntry::dialogItem, self, 2200 + index);
        at<gameAbi::Method<void>>(at<P>(widget, 0), 0xac)(widget);
    }
    invoke(gameEntry::sequenceDialogKey, self, key);
    if (key == VK_TAB) {
        P focus = at<P>(puzzle::manager(), 8);
        int next = focus ? at<int>(focus, 0x24) - 2200 : -1;
        if (unsigned(next) < 5) {
            index = next;
            redraw();
        }
    }
    if (*game<P>(0x5677f7) == 3) {
        std::snprintf(input, 14, "%.13s", answer);
        invoke(0x4befb9, self);
    }
}

extern "C" void __fastcall ClickPinKey(P self, void *, P widget, int event)
{
    if (event != 100) return;
    using views::invoke;
    int id = at<int>(widget, 0x24);
    int &entered = at<int>(self, 0x4db);
    int &shown = at<int>(self, 0x4f4);
    P panel = at<P>(self, 0x1bd);
    unsigned char color[] = {0, 0, 255};
    auto clear = [&] { views::invoke(0x440c9f, self, panel); };
    auto show = [&](int message) {
        views::invoke(0x440d3b, self, panel, message, at<P>(self, 0x196), color, 0);
    };
    auto wait = [](int ms) { game<void(__cdecl *)(int, int)>(gameEntry::waitPuzzleInput)(ms, 2); };
    if (!entered && id != 2210) clear();
    switch (id) {
    case 1: case 2:
        invoke(gameEntry::endDialog, self, 0);
        return;
    case 2211:
        if (invoke<int>(0x47b109, self)) {
            if (at<int>(self, 0x514) >= 0) {
                show(at<int>(self, 0x514));
                wait(2000);
            }
            *game<P>(0x5677f7) = 1;
            invoke(gameEntry::endDialog, self, 0);
            return;
        }
        if (at<int>(self, 0x518) >= 0) {
            show(at<int>(self, 0x518));
            wait(170);
            for (int i = 0; i < 6; ++i) {
                clear();
                wait(170);
                show(at<int>(self, 0x518));
                wait(170);
            }
        }
        [[fallthrough]];
    case 2210:
        entered = 0;
        std::memset(self + 0x4df, 0, 21);
        if (at<int>(self, 0x510) >= 0) show(at<int>(self, 0x510));
        else clear();
        shown = 0;
        return;
    }
    int digit = id - 2200;
    if (unsigned(digit) > 9) return;
    int mask = at<int>(self, 0x4fc);
    if (shown < at<int>(self, 0x4f8) && mask >= 0) {
        unsigned char text[] = {static_cast<unsigned char>(mask ? mask : '0' + digit), 0};
        P canvas = invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), P{});
        Pixel out{};
        at<Pixel *(__thiscall *)(P, Pixel *, unsigned)>(at<P>(canvas, 0), 0x2c)(canvas, &out, 0xff0000);
        CopyBitmapText(canvas, nullptr, at<int>(panel, 0x14) + at<int>(self, 0x500) + shown * at<int>(self, 0x508),
                       at<int>(panel, 0x18) + at<int>(self, 0x504), text);
        invoke(gameEntry::finishWindowPaint, puzzle::manager());
        ++shown;
    }
    if (unsigned(entered) < 19) self[0x4df + entered++] = static_cast<unsigned char>('0' + digit);
}
