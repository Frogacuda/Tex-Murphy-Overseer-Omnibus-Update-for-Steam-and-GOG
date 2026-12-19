#include "../../game/save-record.h"
namespace savedProfiles
{
using AddRow = void(__cdecl *)(P, P, const char *);
}

extern "C" void __fastcall EnumerateSavedGames(P self, void *, P list, savedProfiles::AddRow add)
{
    using views::invoke;
    invoke(gameEntry::selectPointerStyle, at<P>(puzzle::manager(), 0xd4), 6);
    auto change = game<int(__cdecl *)(P)>(0x51a5f0);
    if (!change(game<P>(0x53e86c))) {
        char pattern[36]{};
        std::snprintf(pattern, sizeof(pattern), "%.32s.*", reinterpret_cast<char *>(self + 1));
        WIN32_FIND_DATAA file{};
        HANDLE search = FindFirstFileA(pattern, &file);
        if (search != INVALID_HANDLE_VALUE) {
            unsigned count = 0;
            bool more;
            do {
                unsigned char header[256]{};
                if (!invoke<int>(0x4917d6, self, file.cFileName, header, 0)) {
                    if (add) add(list, header, file.cFileName);
                    else invoke<int>(gameEntry::addListRow, list, file.cFileName, 0);
                }
                more = FindNextFileA(search, &file) != FALSE;
                if (++count & 7) game<void(__cdecl *)(int, int)>(gameEntry::waitPuzzleInput)(1, 1);
            } while (more);
            FindClose(search);
        }
        change(game<P>(0x540744));
    }
    invoke(gameEntry::selectPointerStyle, at<P>(puzzle::manager(), 0xd4), 5);
}

// Each row is a space-padded record. The sorting keys precede the visible
// columns and the description terminates the entire record.
extern "C" void __cdecl AppendSavedGame(P list, P header, const char *filename)
{
    size_t length = std::strlen(filename);
    if (length < 3) return;
    const char *digits = filename + length - 3;
    int slot = 0;
    for (int i = 0; i < 3; ++i) {
        if (digits[i] < '0' || digits[i] > '9') return;
        slot = slot * 10 + digits[i] - '0';
    }
    game<unsigned *>(0x567150)[slot / 32] |= 1u << (slot % 32);
    char row[283];
    std::memset(row, ' ', sizeof(row));
    std::memcpy(row + 0x87, digits, 3);
    row[10] = char(header[0x42] + 32);
    for (int i = 0; i < 5; ++i) row[11+i] = char(header[0x44+i] + 32);
    auto field = [&](int offset, int width, const char *value) {
        std::memcpy(row + offset, value, (std::min)(size_t(width), std::strlen(value)));
    };
    char text[128]{}, label[100]{};
    game<int(__cdecl *)(char *, P)>(0x41f1f0)(text, header + 0x42);
    field(0x10, 9, text);
    game<int(__cdecl *)(char *, P)>(0x41f233)(text, header + 0x46);
    field(0x19, 9, text);
    auto resource = [&](int id) {
        return views::invoke<char *>(gameEntry::getString, gameAbi::slot(gameSlot::resources), id, label, 100);
    };
    std::snprintf(text, sizeof(text), "%s %d", resource(21), int(header[0x41]));
    field(0x47, 13, text);
    game<void(__cdecl *)(P, char *, int)>(0x447d40)(header, text, 51);
    field(0x54, 51, text);
    std::snprintf(text, sizeof(text), "%-5d", int(at<short>(header, 0xdf)));
    field(0x41, 6, text);
    field(0x22, 31, resource(7000 + header[0xde]));
    std::snprintf(row + 0x8b, sizeof(row) - 0x8b, "%.143s", reinterpret_cast<char *>(header + 0x49));
    views::invoke<int>(gameEntry::addListRow, list, row, 0);
}

extern "C" void __fastcall PopulateSavedGames(P self, void *)
{
    using views::invoke;
    P dialog = at<P>(self, 0);
    constexpr int columns[] = {0x87, 0x10, 0x19, 0x47, 0x54, 0x8b};
    for (int i = 0; i < 6; ++i) {
        P column = self + 4 + i * 44;
        P widget = savedProfiles::profileItem(dialog, at<int>(column, 0));
        auto bounds = at<raster::Region>(widget, 0x14);
        at<raster::Region>(column, 4) = at<raster::Region>(column, 20) = bounds;
        at<int>(column, 40) = at<int>(widget, 0x2c);
        invoke(gameEntry::disableWindow, widget);
        at<int>(column, 36) = columns[i];
    }
    at<int>(self, 0x4c) = at<int>(self, 0x70);
    invoke(0x46ca2f, self);
    game<void(__cdecl *)(P, P)>(0x41f33f)(dialog, game<P>(0x53f978));
    P list = savedProfiles::profileItem(dialog, 2002);
    at<int>(list, 0xbc) = 0;
    at<int>(list, 0xb4) = 0x87;
    at<int>(list, 0xc8) = game<P>(0x53f9c0)[*game<int *>(0x53f9bc)];
    at<int>(list, 0x9c) = 1001 - at<int>(list, 0x98);
    at<int>(list, 0xa4) = 1000 * 283 + 16 - at<int>(list, 0xa0);
    game<void(__cdecl *)()>(0x46ca0b)();
    EnumerateSavedGames(game<P>(gameSlot::profile), nullptr, list, AppendSavedGame);
    if (invoke<int>(0x4e54fe, list)) {
        unsigned char row[284]{};
        invoke(0x4e4edf, list);
        invoke(gameEntry::chooseRow, list, 0);
        invoke(0x4e53ad, list, 0, row);
        invoke(0x46d15c, self, row);
        ShowSavedDetails(self, nullptr, row);
    }
}

extern "C" int __fastcall ReadSaveRecord(P state, void *, char *name, P header, int flags)
{
    using views::invoke;
    auto change = game<int(__cdecl *)(P)>(0x51a5f0);
    if ((flags & 1) && change(game<P>(0x53e86c))) return -1;
    state[0x200a] = 0;
    P reader = gameAbi::slot(gameSlot::packReader);
    P file = invoke<P>(gameEntry::openGameArchive, reader, name, 0);
    int result = -1;
    if (file) {
        if (at<int>(file, 0x15a) == 0x2000) {
            P filter = *game<P *>(0x53b118);
            result = savedProfiles::loadRecord(state, header, (flags & 2) != 0, filter != nullptr,
                [&](P out, int bytes) { return invoke<int>(gameEntry::readStream, reader, file, out, bytes); },
                [&](P list) { invoke(0x425348, filter, list); });
        }
        invoke(gameEntry::closeStream, reader, file);
    }
    if (flags & 1) change(game<P>(0x540774));
    return result;
}

extern "C" int __fastcall SortSaveColumn(P self, void *, int x, int y)
{
    using views::invoke;
    int column = 1;
    for (; column <= 6; ++column) {
        P button = self+4+(column-1)*0x2c;
        if (x >= at<int>(button,0x14) && x <= at<int>(button,0x1c) &&
            y >= at<int>(button,0x18) && y <= at<int>(button,0x20)) break;
    }
    if (column > 6) return 0;
    if (column == 3) column = 2;
    P list = invoke<P>(gameEntry::dialogItem, at<P>(self, 0), 2002);
    int &previous = *game<int *>(0x53f9bc);
    auto &descending = game<P>(0x53f9c0)[column];
    if (previous == column) descending ^= 1;
    previous = column;
    at<int>(list, 0xc8) = descending;
    // Offsets into the game's fixed-width save list row.
    static constexpr int offsets[] = {0,135,10,10,71,84,139};
    static constexpr int lengths[] = {0,4,6,6,13,51,144};
    at<int>(list, 0xb4) = offsets[column];
    at<int>(list, 0xb8) = lengths[column];
    int selected = invoke<int>(gameEntry::currentSelection, list);
    int count = invoke<int>(0x4e54fe, list);
    unsigned char row[512]{}, saved[512]{};
    for (int i = 0; i < count; ++i) {
        invoke(0x4e53ad, list, i, row);
        if (i == selected) memcpy(saved, row, sizeof(row));
        invoke(0x4e4e3b, list, i, row);
    }
    invoke(0x4e4edf, list);
    if (selected >= 0 && selected < count) {
        int index = invoke<int>(0x4e5174, list, saved);
        if (index >= 0) invoke(gameEntry::chooseRow, list, index);
    }
    views::dispatch(list, 0xb4);
    return 1;
}
