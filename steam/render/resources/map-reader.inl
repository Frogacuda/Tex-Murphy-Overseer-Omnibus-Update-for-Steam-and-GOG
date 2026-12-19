Bytes readMap(HFILE file)
{
    LONG saved = _llseek(file, 0, FILE_CURRENT);
    require(saved != -1, "map handle");
    LONG size = _llseek(file, 0, FILE_END);
    _llseek(file, saved, FILE_BEGIN);
    require(size > 32 && size < 64 * 1024 * 1024, "map length");
    Bytes content(size);
    _llseek(file, 0, FILE_BEGIN);
    auto n = _lread(file, content.data(), size);
    _llseek(file, saved, FILE_BEGIN);
    require(n == content.size(), "map read");
    return content;
}
