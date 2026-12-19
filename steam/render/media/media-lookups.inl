namespace movieArchive {
struct Footer { DWORD length, span, type, signature; };
static_assert(sizeof(Footer) == 16);
}

// Footer spans include their own header. A successful lookup leaves the
// file positioned at the payload. A malformed chain returns to EOF.
extern "C" int __cdecl LookupMovieFooter(HFILE file, DWORD type, movieArchive::Footer *footer, int *skipped)
{
    if (file == HFILE_ERROR || !footer || !skipped) return 0;
    *skipped = 0;
    LONG position = _llseek(file, -16, FILE_END);
    while (position >= 0 && _lread(file, footer, 16) == 16) {
        DWORD span = footer->span;
        if (footer->signature != 0x544f4f46 || !span || (span & 511) ||
            span > DWORD(position) + 16 || footer->length >= span - 16) break;
        LONG start = LONG(DWORD(position) + 16 - span);
        if (footer->type == type)
            return _llseek(file, start, FILE_BEGIN) == start;
        *skipped = 1;
        if (start < 16) break;
        position = _llseek(file, start - 16, FILE_BEGIN);
    }
    _llseek(file, 0, FILE_END);
    return 0;
}

// Preserve existing absolute paths. A stale disc prefix can be shortened
// in place. The native player owns the file open and its error reporting.
extern "C" int __cdecl ResolveMovieVolume(char *path, int) noexcept
{
    if (!path || !*path) return 0;
    if (path[1] == ':' && (path[2] == '\\' || path[2] == '/') &&
        GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
        std::memmove(path + 1, path + 2, std::strlen(path + 2) + 1);
        path[0] = '.';
    }
    return 1;
}
