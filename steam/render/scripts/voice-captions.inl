static int readCaptionTrack(const char *path, P *out, int *count, unsigned language)
{
    if (!path || !out || !count) return 0;
    *out = nullptr;
    *count = 0;
    // OpenFile truncates the resolved path to the 128-byte OFSTRUCT field.
    HANDLE handle = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE) return 0;
    struct Close { HANDLE file; ~Close() { CloseHandle(file); } } close{handle};
    HFILE file = reinterpret_cast<HFILE>(handle);
    movieArchive::Footer footer{};
    int skipped = 0;
    LONG end = _llseek(file, 0, FILE_END);
    LONG base;
    DWORD header[8], entry[4];
    // A later subtitle revision can omit a track present in the preceding
    // block. Only an empty entry permits fallback, never a corrupt record.
    for (;;) {
        if (!findFooterBefore(file, end, 0x726c7454, &footer, &skipped)) return 0;
        base = _llseek(file, 0, FILE_CURRENT);
        if (base < 0 || base >= end || footer.length < 48 ||
            _lread(file, header, sizeof(header)) != sizeof(header) ||
            header[0] != 0x74706353 || (header[1] != 10 && header[1] != 11) ||
            language >= (footer.length-32)/16 ||
            _llseek(file, language*16, FILE_CURRENT) < 0 ||
            _lread(file, entry, sizeof(entry)) != sizeof(entry)) return 0;
        if (entry[1] || entry[2]) break;
        end = base;
    }
    DWORD offset = entry[0], bytes = entry[2];
    if (!entry[1] || offset < 48 + language*16 || offset > footer.length ||
        bytes > footer.length-offset || entry[1] > bytes/21 ||
        _llseek(file, base + offset, FILE_BEGIN) < 0) return 0;
    P data = views::allocate(bytes);
    if (!data) return 0;
    // A subtitle record starts with its byte span and four timing/style
    // fields. Normalize() walks this list without an end pointer.
    bool valid = _lread(file, data, bytes) == bytes;
    DWORD pos = 0;
    for (DWORD i = 0; valid && i < entry[1]; ++i) {
        if (bytes-pos < 21) { valid = false; break; }
        DWORD span = at<DWORD>(data, pos);
        if (span < 21 || span > bytes-pos || !memchr(data+pos+20, 0, span-20)) {
            valid = false;
            break;
        }
        pos += span;
    }
    if (!valid) {
        game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(data);
        return 0;
    }
    *out = data;
    *count = entry[1];
    return header[1];
}

extern "C" int __cdecl ReadMovieText(const char *path, P *out, int *count, unsigned language)
{
    const int english=readCaptionTrack(path,out,count,language);
    if (!path || !out || !count || language || !translation::active()) return english;
    auto release=game<void(__cdecl *)(P)>(gameEntry::freeGameObject);
    P alternate=nullptr;
    int n=0, type=0;
    if (translation::track()) type=readCaptionTrack(path,&alternate,&n,translation::track());
    std::unique_ptr<unsigned char,decltype(release)> owned(alternate,release);
    if (!english && !type) return 0;
    if (!type || (english && type!=english)) {
        n=0;
        int i=0;
        while (i<*count && !translation::cue(path,unsigned(i+1))) ++i;
        if (i==*count) return english;
    }
    try {
        using namespace localizedCaptions;
        int total=0;
        auto data=merge(unpack(*out,*count),unpack(alternate,n),
            [&](unsigned row) { return translation::cue(path,row); },total);
        if (total && data.size()<=0x7fffffff) {
            P resolved=views::allocate(unsigned(data.size()));
            if (resolved) {
                memcpy(resolved,data.data(),data.size());
                if (*out) release(*out);
                *out=resolved;
                *count=total;
                return english ? english : type;
            }
        }
    } catch (...) {
        // Allocation failure leaves the original English buffer intact.
    }
    return english;
}

namespace voiceCaption {
using views::invoke;
using views::dispatch;

extern "C" void __fastcall ClearVoiceCaption(P owner, void *)
{
    if (!gameAbi::slot(gameSlot::settings)) return;
    invoke(0x4c7f95, puzzle::manager(), owner, 0x154);
    VoiceReset(owner, nullptr, nullptr, 0);
    if (P data = at<P>(owner, 0x11f)) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(data);
    at<P>(owner, 0x11f) = at<P>(owner, 0x11b) = nullptr;
    at<int>(owner, 0x117) = at<int>(owner, 0x113) = 0;
    at<int>(owner, 0x123) = -1;
}

extern "C" void __fastcall StartVoiceCaption(P owner, void *, const char *path, int)
{
    if (!at<int>(gameAbi::slot(gameSlot::settings), 0x169)) return;
    ClearVoiceCaption(owner, nullptr);
    P &data = at<P>(owner, 0x11f);
    if (!ReadMovieText(path, &data, &at<int>(owner, 0x117), 0)) return;
    at<P>(owner, 0x11b) = data;
    at<int>(owner, 0x10b) = at<int>(data, 12);
    invoke(0x49b947, owner);
    invoke(0x4c801f, puzzle::manager(), owner, 0x154, 88);
    at<DWORD>(owner, 0x10f) = timeGetTime();
    dispatch(owner, 0x84, 0x154);
}

static void lines(P owner, P canvas, char *text, bool overlay)
{
    if (overlay) VoiceBackground(owner, nullptr, canvas);
    int x = at<int>(owner, 0x14), y = at<int>(owner, 0x18);
    int width = std::abs(at<int>(owner, 0x1c)-x) - 15;
    P font = *game<P *>(0x53e860);
    at<P>(canvas, 0x68) = font;
    using Wrap = char *(__cdecl *)(char *,int,int,char *,int *,P,int);
    while (text && *text) {
        char line[512]{};
        int pixels = 0;
        char *next = game<Wrap>(gameEntry::wrapMovieCaption)(text, width, 3, line, &pixels, font, 1);
        if (!next || next <= text) break;
        at<Pixel>(canvas, 0x90) = *game<Pixel *>(0x594058);
        at<int>(canvas, 0x4c) = x+9;
        at<int>(canvas, 0x50) = y+7;
        if (overlay) VoiceShadow(canvas, nullptr, line, 0);
        else invoke(gameEntry::drawText, canvas, line, 0);
        Pixel color{};
        at<Pixel>(canvas, 0x90) = *invoke<Pixel *>(0x46b253, gameAbi::slot(gameSlot::chapter), &color, at<int>(owner, 0x10b));
        at<int>(canvas, 0x4c) = x+8;
        at<int>(canvas, 0x50) = y+6;
        if (overlay) VoiceText(canvas, nullptr, line, 0);
        else invoke(gameEntry::drawText, canvas, line, 0);
        y += 20;
        text = next;
    }
}

extern "C" void __fastcall DrawVoiceCaption(P owner, void *, int)
{
    char *text = dispatch<char *>(owner, 0xcc);
    if (!text || !*text || !at<int>(gameAbi::slot(gameSlot::settings), 0x169)) return;
    controlPaint::Paint paint(nullptr);
    lines(owner, paint.canvas, text, true);
}

extern "C" void __fastcall DrawVoiceToCanvas(P owner, void *, int, P canvas)
{
    char *text = dispatch<char *>(owner, 0xcc);
    if (!text || !*text || !at<int>(gameAbi::slot(gameSlot::settings), 0x169)) return;
    P manager = puzzle::manager();
    bool primary = at<P>(manager, 0x1c) == canvas;
    if (primary) invoke(0x4c6110, manager);
    lines(owner, canvas, text, false);
    if (primary) invoke(0x4c6140, manager);
}

extern "C" void __fastcall AppendTranscript(P owner, void *, char *line, int special)
{
    int &alternate = *game<int *>(0x540eec);
    int style = special ? 2 : int(alternate != 0);
    if (!special) alternate = !alternate;
    P list = at<P>(owner, 0x101);
    int first = invoke<int>(0x4e54fe, list);
    invoke(0x4e9768, at<P>(owner, 0x105), line, 0);
    int end = invoke<int>(0x4e54fe, list);
    for (int i = first; i < end; ++i) invoke(0x4e5322, list, i, style);
    invoke(gameEntry::chooseRow, list, end-1);
    invoke(0x4e5dcd, list);
    dispatch(list, 0xb4);
}
}
