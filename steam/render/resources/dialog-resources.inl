namespace dialogResources {
using views::invoke;
using views::dispatch;

// Control titles can mix literal text with space-delimited layout and
// animation options. A pair of carets quotes a literal run, including spaces.
extern "C" char *__fastcall ParseControlTitle(P, void *, char *text, short *x, short *y,
    short *width, short *height, char *archive, char *member, int *frames, P sequence,
    int *delay, int *option, int *dx, int *dy)
{
    if (!text || !*text) return text;
    char *label = game<char *>(0x593f00);
    char *out = label;
    auto append = [&](char c) { if (out < label + 255) *out++ = c; };
    while (true) {
        char *spaces = text;
        while (*text == ' ') ++text;
        if (*text == '^') {
            ++text;
            while (*text && *text != '^') append(*text++);
            if (*text) ++text;
            continue;
        }
        char *start = text;
        bool recognized = false;
        if (*text && text[1] == ':' && text[2]) {
            char *value = text + 2;
            int number = std::atoi(value);
            recognized = true;
            switch (text[0] | 0x20) {
            case 'x': *x = short(number); break;
            case 'y': *y = short(number); break;
            case 'w': *width = short(number); break;
            case 'h': *height = short(number); break;
            case 'd': *delay = number; break;
            case 'i': *dx = number; break;
            case 'j': *dy = number; break;
            case 'n': *frames = number; break;
            case 'o': *option = number; break;
            case 's': case 'f': {
                bool path = (text[0] | 0x20) == 'f';
                char *dest = path ? archive : member;
                size_t count = std::min<size_t>(std::strcspn(value, " "), path ? 269 : 12);
                std::memcpy(dest, value, count);
                dest[count] = 0;
                break;
            }
            case 'a': {
                int i = 0;
                while (i < 19 && value[i] >= '0' && value[i] <= '9') {
                    sequence[i] = static_cast<unsigned char>(value[i] - '0');
                    ++i;
                }
                sequence[i] = 255;
                break;
            }
            default: recognized = false; break;
            }
            if (recognized) {
                text = value;
                while (*text && *text != ' ') ++text;
                while (*text == ' ') ++text;
                continue;
            }
        }
        while (spaces < start) append(*spaces++);
        if (!*text) break;
        while (*text && *text != ' ') append(*text++);
    }
    *out = 0;
    return *label ? label : nullptr;
}

extern "C" P __fastcall InitDialogButton(P self, void *, char *caption, int x, int y,
    int w, int h, P parent, int id, unsigned flags, char *archive, char *member,
    int frames, P sequence, int delay, int option, int dx, int dy)
{
    at<raster::Region>(self, 0x14) = {};
    at<P>(self, 0) = game<P>(0x52a000);
    at<int>(self, 12) = 0;
    invoke(0x4bedc8, self, caption, x, y, w, h, parent, id, flags);
    at<P>(self, 0) = game<P>(0x52e518);
    at<raster::Region>(self, 0xb0) = {};
    at<raster::Region>(self, 0xef) = {};
    at<P>(self, 0x84) = at<P>(self, 0x88) = at<P>(self, 0x8c) = nullptr;
    std::memset(self + 0x90, 0, 5);
    std::memset(self + 0x96, 0, 0x12);
    at<int>(self, 0xc0) = 0;
    self[0xc4] = 1;
    self[0xc5] = self[0xc6] = 0;
    if (archive && *archive && member && *member)
        LoadButtonArtwork(self, nullptr, archive, member);
    invoke(0x4ce11b, self, frames, sequence, delay, option, dx, dy);
    return self;
}

static void title(const wchar_t *source, char (&dest)[256])
{
    if (!WideCharToMultiByte(CP_ACP, 0, source, -1, dest, sizeof dest, nullptr, nullptr))
        dest[0] = 0;
}

static void addControl(P self, const wchar_t *field, DLGITEMTEMPLATE *item, int index)
{
    if (field[0] != 0xffff) return;
    unsigned style = item->style;
    unsigned flags = 0;
    if (style & WS_GROUP) flags |= 0x20;
    if (!(style & WS_VISIBLE)) flags |= 2;
    if (style & WS_DISABLED) flags |= 8;
    if (style & WS_TABSTOP) flags |= 0x400;

    char text[256], archive[270]{}, member[13]{};
    unsigned char sequence[20]{254};
    int frames = 0, delay = 150, option = 0, dx = 0, dy = 0;
    title(field + 2, text);
    char *caption = ParseControlTitle(self, nullptr, text, &item->x, &item->y, &item->cx, &item->cy,
                                    archive, member, &frames, sequence, &delay, &option, &dx, &dy);
    if (index>=0) translation::dialog(at<int>(self,0x8c),index,caption);
    int x = item->x, y = item->y, w = item->cx, h = item->cy, id = item->id;
    auto create = [&](unsigned size, unsigned ctor, auto... args) -> P {
        P control = views::allocate(size);
        return control ? invoke<P>(ctor, control, args...) : nullptr;
    };
    auto frame = [&](char *label, unsigned extra) {
        create(0x84, 0x4ecfa0, label, x, y, w, h, self, id, flags | extra);
    };
    // Standard Win32 class ordinals in the original dialog resources.
    switch (field[1]) {
    case 0x80:
        switch (style & BS_TYPEMASK) {
        case BS_GROUPBOX: frame(caption, 0x20080); return;
        case BS_CHECKBOX: case BS_AUTOCHECKBOX:
            create(0x94, 0x4d7800, caption, x, y, w, h, self, id, flags | 0x40); return;
        case BS_RADIOBUTTON: case BS_AUTORADIOBUTTON:
            create(0x94, 0x4d5fd0, caption, x, y, self, id, flags | 0x40); return;
        case BS_DEFPUSHBUTTON: flags |= 0x2100; break;
        case BS_OWNERDRAW: flags |= 0x200; break;
        }
        if (P button = views::allocate(0x107))
            InitDialogButton(button, nullptr, caption, x, y, w, h, self, id, flags, archive, member,
                             frames, sequence[0] == 254 ? nullptr : sequence, delay, option, dx, dy);
        break;
    case 0x81:
        if (style & 8) flags |= 0x100000;
        if (style & 0x800) flags |= 0x200000;
        create(0xa8, 0x4ce280, x, y, w, 255, self, id, flags);
        break;
    case 0x82:
        if (style == 7 || style == 8) { frame(nullptr, style == 7 ? 0x10080 : 0x80); break; }
        if (!(style & 3)) flags |= 0x10;
        else if (style & 2) flags |= 0x4000;
        if (P label = create(0x8c, 0x4e9aa0, caption, x, y, w, h, self, id, flags | 0x80))
            if (at<int>(self, 12)) invoke(gameEntry::setRestore, label);
        break;
    case 0x83:
        if (style & 1) flags |= 1;
        if (style & 2) flags |= 4;
        if (style & 16) flags |= 0x200;
        if (style & 8) flags |= 0x40000000;
        create(0xe4, gameEntry::initListControl, x, y, w, h, self, id, flags);
        break;
    case 0x84:
        if (style & SBS_VERT) create(0xf1, 0x4dc110, x, y, w, h, self, id, flags);
        else create(0xbc, 0x4ea440, x, y, w, h, self, id, flags);
        break;
    case 0x85:
        if (style & 0x100) flags |= 4;
        if (style & 16) flags |= 0x200;
        create(0xb0, 0x4df860, x, y, w, h, self, id, flags);
        break;
    default:
        create(0x8c, 0x4e9aa0, game<char *>(0x55ea8c), x, y, w, h, self, id, flags | 0x80);
    }
}

extern "C" void __fastcall CreateDialogControl(P self, void *, const wchar_t *field, DLGITEMTEMPLATE *item)
{
    addControl(self,field,item,-1);
}

static const wchar_t *skipField(const wchar_t *field)
{
    return *field == 0xffff ? field + 2 : field + std::wcslen(field) + 1;
}

static P alignedItem(const wchar_t *field)
{
    return reinterpret_cast<P>((reinterpret_cast<uintptr_t>(field) + 3) & ~uintptr_t(3));
}

extern "C" int __fastcall CreateFormWindow(P self, void *)
{
    static_assert(sizeof(DLGTEMPLATE) == 18 && sizeof(DLGITEMTEMPLATE) == 18);
    unsigned resource = 0;
    auto form = invoke<DLGTEMPLATE *>(0x4d9a84, at<P>(self, 0x94), at<int>(self, 0x8c), &resource);
    // This parser consumes standard dialog templates. Extended templates
    // (including the unused screen saver warning) have different field offsets.
    if (!form || form->style == 0xffff0001u) {
        at<int>(self, 0x88) = -1;
        if (P message = views::allocate(0x115)) {
            invoke(gameEntry::initGameMessage, message, game<P>(0x55ea6c), game<P>(0x55ea64), 2);
            invoke(gameEntry::runModalDialog, message);
            dispatch(message, 0x9c, 1);
        }
        return 0;
    }
    auto horizontal = [&](int units) { return units * at<int>(self, 0xe1) / 4; };
    auto vertical = [&](int units) { return units * at<int>(self, 0xe5) / 8; };
    int border = at<int>(self, 0xf9);
    int header = at<int>(self, 0xc8) = (form->style & WS_CAPTION)
        ? at<P>(at<P>(puzzle::manager(), 0xa0), 0)[9] + border : 0;
    int &w = at<int>(self, 0xf1), &h = at<int>(self, 0xf5);
    if (!w) w = horizontal(form->cx) + 2 * border;
    if (!h) h = vertical(form->cy) + 2 * border + header;
    P screen = at<P>(puzzle::manager(), 0x1c);
    int &x = at<int>(self, 0xe9), &y = at<int>(self, 0xed);
    if (x == -1) x = at<int>(screen, 8) / 2 - w / 2;
    if (y == -1) y = at<int>(screen, 12) / 2 - h / 2;
    const wchar_t *caption = skipField(skipField(reinterpret_cast<const wchar_t *>(form + 1)));
    char text[256];
    title(caption, text);
    translation::dialog(at<int>(self,0x8c),-1,text);
    invoke(0x4bedc8, self, text, x, y, w, h, at<P>(self, 0x30), at<int>(self, 0x24), 0);
    auto next = skipField(caption);
    if (form->style & DS_SETFONT) next = skipField(next + 1);
    for (unsigned i = 0; i < form->cdit; ++i) {
        P data = alignedItem(next);
        auto item = *reinterpret_cast<DLGITEMTEMPLATE *>(data);
        item.x = short(horizontal(item.x) + border + x);
        item.y = short(vertical(item.y) + border + header + y);
        item.cx = short(horizontal(item.cx));
        item.cy = short(vertical(item.cy));
        auto field = reinterpret_cast<const wchar_t *>(data + sizeof item);
        addControl(self, field, &item, i);
        next = skipField(skipField(field)) + 1;
    }
    return 1;
}
}
