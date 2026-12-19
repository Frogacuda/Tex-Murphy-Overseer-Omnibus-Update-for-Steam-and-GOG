namespace movieSequence {
using views::invoke;

extern "C" int __fastcall ReadMovieSequence(P s, void *, const char *file, int mode)
{
    invoke(0x48de01, s);
    using Load = int(__cdecl *)(const char *, P *, int *, int);
    int type = game<Load>(0x4437af)(file, &at<P>(s, 0x90), &at<int>(s, 0x98), 0);
    P record = at<P>(s, 0x90);
    bool convert = type == 10 && (mode == 3 || mode == 6 || mode == 8);
    for (int j = 0; j < at<int>(s, 0x98); ++j, record += at<int>(record, 0x0))
    {
        P out = record + 20;
        for (P src = out; *src; ++src)
        {
            if (*src == 13)
                continue;
            *out++ = (*src == 10 || *src == 9) ? 32 : *src;
        }
        *out = 0;
        if (convert)
        {
            constexpr double scale = 134.54;
            at<int>(record, 0x4) = at<int>(record, 0x4) > 1 ? int(at<int>(record, 0x4) * scale) : 1;
            if (at<int>(record, 0x8) != -1)
                at<int>(record, 0x8) = int(at<int>(record, 0x8) * scale);
        }
    }
    if (type != 10 && type != 11)
    {
        at<P>(s, 0x90) = nullptr;
        at<int>(s, 0x98) = 0;
    }
    return type;
}
} // namespace movieSequence
