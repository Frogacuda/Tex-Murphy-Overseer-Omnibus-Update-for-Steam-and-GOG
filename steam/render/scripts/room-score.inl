using ScoreTrigger = int(__cdecl *)(unsigned, unsigned, unsigned);
extern "C" unsigned __stdcall LoadScoreData(const unsigned char *, unsigned, unsigned short *, ScoreTrigger);
extern "C" unsigned __stdcall MIDIUnInitSong(unsigned);

namespace scoreFiles
{
static int read(const char *archive, const char *stem, const char *extension, P &data)
{
    char member[20]{};
    if (sprintf_s(member, "%.15s%s", stem, extension) < 0) return -1;
    P manager = gameAbi::slot(gameSlot::packReader);
    P file = views::invoke<P>(gameEntry::openGameArchive, manager, archive, 0);
    if (!file) return -1;
    int length = views::invoke<int>(gameEntry::readArchiveMember, manager, file, member, &data);
    views::invoke(gameEntry::closeStream, manager, file);
    return length;
}
}

extern "C" int __cdecl LoadRoomScore(unsigned index)
{
    if (!*game<unsigned short *>(0x53a88c) || index >= 8) return 1;
    auto handle = game<unsigned short *>(0x563944);
    MIDIUnInitSong(*handle);
    *game<unsigned *>(0x563948) = index;
    auto release = game<void(__cdecl *)(P)>(gameEntry::freeGameObject);
    P &song = *game<P *>(0x53a894);
    releaseScoreBuffer();
    const char *stem = game<const char *>(0x53a8b0) + 15 * index;
    int bytes = scoreFiles::read("music.ls", stem, ".hmi", song);
    if (bytes <= 0) return 1;

    // Each branch table has a four-byte header and 100 bytes of choices.
    P table = nullptr;
    int size = scoreFiles::read("musictbl.ls", stem, ".tbl", table);
    if (size != 104 || !table) {
        if (table) release(table);
        return 1;
    }
    memcpy(game<P>(0x563cf0), table, size);
    release(table);
    if (LoadScoreData(song, bytes, handle, game<ScoreTrigger>(0x415542))) {
        ShowMusicError();
        return 1;
    }
    *game<P>(0x53a8a4) = 1;
    return 0;
}

extern "C" int __fastcall SelectDirectoryEntry(P self, void *, int index, int report)
{
    P directory = at<P>(self, 0x10);
    P &entry = at<P>(self, 0x14);
    entry = nullptr;
    if (directory && index >= 0 && index < at<short>(directory, 0)) {
        unsigned offset = at<unsigned short>(directory, 16 + 2 * index);
        if (offset != 0xffff) {
            entry = directory + offset;
            return 1;
        }
    }
    if (report & 255) {
        char message[110]{}, title[101]{};
        P resources = gameAbi::slot(gameSlot::resources);
        views::invoke(gameEntry::getString, resources, 7, message, 100);
        if (char *marker = strchr(message, '*')) {
            char number[16]{};
            int digits = sprintf_s(number, "%d", index);
            memset(marker, ' ', 6);
            memcpy(marker, number, std::min(6, digits));
        }
        char *heading = views::invoke<char *>(gameEntry::getString, resources, 6, title, 100);
        views::invoke(gameEntry::windowMessageDialog, at<P>(puzzle::manager(), 4), message, heading, 2);
    }
    return 0;
}

extern "C" unsigned __stdcall MIDISongDone(unsigned);
extern "C" unsigned __stdcall MIDIReleaseDrivers();

extern "C" void __cdecl SuspendRoomScore()
{
    auto &released = *game<P>(0x53a8a0);
    if (!*game<unsigned short *>(0x53a88c) || released) return;
    unsigned handle = *game<unsigned short *>(0x563944);
    if (!MIDISongDone(handle)) *game<P>(0x53a89c) = 1;
    // Uninitializing the song already stops playback on the music worker.
    MIDIUnInitSong(handle);
    *game<P>(0x53a8a4) = 0;
    MIDIReleaseDrivers();
    releaseScoreBuffer();
    released = 1;
}
