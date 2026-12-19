extern "C" int __cdecl TrimPlayerName(char *name)
{
    char *start = name;
    while (*start == ' ') ++start;
    size_t length = std::strlen(start);
    while (length && start[length-1] == ' ') --length;
    std::memmove(name, start, length);
    name[length] = 0;
    for (const char *p = name; *p; ++p) {
        if ((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'z') ||
            (*p >= 'A' && *p <= 'Z') || std::strchr("_- .~", *p)) continue;
        return 0;
    }
    return length != 0;
}

extern "C" P __fastcall InitSceneProgress(P self, void *, P, float total, const char *caption, const char *detail)
{
    views::init(self, 1020, 0x52d840);
    at<raster::Region>(self, 0x212) = {};
    at<float>(self, 0x101) = total;
    std::snprintf(reinterpret_cast<char *>(self + 0x109), 128, "%s", caption ? caption : "");
    std::snprintf(reinterpret_cast<char *>(self + 0x189), 128, "%s", detail ? detail : "");
    constexpr unsigned char colors[] = {37,200,254, 122,221,254, 1,176,235};
    std::memcpy(self + 0x209, colors, sizeof(colors));
    views::invoke(gameEntry::setRestore, self);
    return self;
}

extern "C" void __fastcall ShowSceneProgress(P self, void *)
{
    using views::invoke;
    at<float>(self, 0x105) = 0;
    invoke(0x4c36a4, self, 0);
    P control = invoke<P>(gameEntry::dialogItem, self, 0x818);
    auto outer = at<raster::Region>(control, 0x14);
    auto &bar = at<raster::Region>(self, 0x212);
    bar = {outer.left + 3, outer.top + 3, outer.right - 4, outer.bottom - 3};
    P canvas = invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), self);
    invoke(gameEntry::shadeViewBorder, self, canvas, bar, 1, 0);
    invoke(gameEntry::finishWindowPaint, puzzle::manager());
}

extern "C" void __fastcall AdvanceSceneGauge(P self, void *, float increment)
{
    float total = at<float>(self, 0x101);
    if (!(total > 0)) return;
    auto &progress = at<float>(self, 0x105);
    progress = (std::min)(progress + increment, total);
    int percent = int(double(progress) * 100 / total);
    char label[32];
    std::snprintf(label, sizeof(label), "%d%%", percent);
    P control = views::invoke<P>(gameEntry::dialogItem, self, 0x819);
    at<gameAbi::Method<void, char *, int>>(at<P>(control, 0), 0xc8)(control, label, 0);
    auto bar = at<raster::Region>(self, 0x212);
    bar.right = bar.left + bar.width() * percent / 100;
    P canvas = views::invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), self);
    SelectCanvasRaster(canvas, nullptr, 0, -1);
    at<int>(canvas, 0x58) = 1;
    auto color = [&](P rgb) {
        Pixel out{};
        unsigned packed = rgb[0] | (rgb[1] << 8) | (rgb[2] << 16);
        at<Pixel *(__thiscall *)(P, Pixel *, unsigned)>(at<P>(canvas, 0), 0x2c)(canvas, &out, packed);
    };
    color(self + 0x209);
    DrawCanvasRectangle(canvas, nullptr, bar.left, bar.top, bar.right, bar.bottom);
    for (int edge = 0; edge < 2; ++edge) {
        color(self + 0x20c + edge * 3);
        at<int>(canvas, 0x4c) = bar.left;
        at<int>(canvas, 0x50) = bar.bottom;
        CanvasLineTo(canvas, nullptr, edge ? bar.right : bar.left, edge ? bar.bottom : bar.top);
        CanvasLineTo(canvas, nullptr, bar.right, bar.top);
    }
    views::invoke(gameEntry::finishWindowPaint, puzzle::manager());
}
