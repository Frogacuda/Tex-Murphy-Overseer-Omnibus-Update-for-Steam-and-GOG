void RetailSelectionHistory::close()
{
    if (!active) return;
    if (offsets) freeGameObject(offsets);
    if (recordData) freeGameObject(recordData);
    recordData = nullptr;
    offsets = nullptr;
    packReader->closeStream(stream);
    active = 0;
}

int RetailSelectionHistory::readLabel(int index, char* dest)
{
    if (!dest || !offsets || unsigned(index)>=offsetCount) return 0;
    int offset = offsets[index];
    if (offset < 0) return 0;
    auto* reader = reinterpret_cast<FontArchiveReader*>(packReader);
    auto* file = reinterpret_cast<FontArchiveFile*>(stream);
    if (reader->Seek(file,offset,0) == -1) return 0;
    struct Entry { unsigned header[2]; char name[256]; } entry;
    __stosd(reinterpret_cast<unsigned long*>(&entry),0,sizeof entry/4);
    if (reader->Read(file,&entry,sizeof entry) != sizeof entry) return 0;
    if (const char *translated=translation::help(index,true)) {
        while ((*dest++=*translated++)!=0) {}
        return 1;
    }
    unsigned i=0;
    while (i+1 < sizeof entry.name && entry.name[i]) {
        dest[i] = entry.name[i];
        ++i;
    }
    dest[i] = 0;
    return 1;
}

void RetailSelectionHistory::insert(int entry)
{
    if (entry<0 || unsigned(entry)>=offsetCount) return;
    if (++position == 50) {
        moveItemBytes(history, history+1, 49*sizeof(int));
        --position;
    }
    moveItemBytes(history+position+1, history+position, (49-position)*sizeof(int));
    history[position] = entry;
    if (count<50) ++count;
}

#pragma pack(push, 1)
struct CaptionFile {
    char prefix[0x117];
    int count, reserved;
    struct Record { int size; int header[4]; char text[1]; } *first;
    void Normalize();
};
#pragma pack(pop)

void CaptionFile::Normalize()
{
    Record* record = first;
    for (int i=0; i<count; ++i) {
        char* out = record->text;
        for (const char* p=out; *p; ++p) {
            if (*p == '\r') continue;
            *out++ = *p == '\n' || *p == '\t' ? ' ' : *p;
        }
        // The original removal loop also clears the vacated bytes.
        while (*out) *out++ = 0;
        record = reinterpret_cast<Record*>(reinterpret_cast<char*>(record)+record->size);
    }
}

int ListBox::FindItemPartial(char* query)
{
    upperName(query);
    for (int i=0; i<count; ++i) {
        auto* label = reinterpret_cast<unsigned char*>(GetItem(i)->text);
        const auto* p = reinterpret_cast<unsigned char*>(query);
        do {
            unsigned c = *label;
            if (c>96) c -= 32;
            if (*p != c) break;
            ++p;
            ++label;
        } while (*p && *label);
        if (!*p) return i;
    }
    return -1;
}
