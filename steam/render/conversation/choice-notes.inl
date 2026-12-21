namespace notes
{
constexpr int capacity = 128, rows = 12;
static void release(P p)
{
    if (p) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(p);
}

static void clear(P self)
{
    for (int i = 0; i < capacity; ++i) {
        P &line = at<P>(self, 0x144 + 4 * i);
        release(line);
        line = nullptr;
    }
}

static int startRow(int used, int lines)
{
    int available = rows - used % rows;
    return lines > available && lines <= rows ? used + available : used;
}
}

extern "C" void __fastcall CloseChoicePanel(P self, void *)
{
    at<P>(self, 0) = game<P>(0x52cdc0);
    notes::release(at<P>(self, 0xf0));
    notes::release(at<P>(self, 0xf4));
    notes::clear(self);
    for (int i = 0; i < 14; ++i) notes::release(at<P>(self, 0xf8 + 4 * i));
    P resources = gameAbi::slot(gameSlot::resources);
    views::invoke(0x4da52a, resources, at<P>(self, 0xec));
    views::invoke(0x4da781, resources, at<P>(self, 0xec));
    puzzle::dispose(at<P>(self, 0xe8));
    views::invoke(0x404260, self);
}

extern "C" void __fastcall LoadChoiceNotes(P self, void *)
{
    using namespace notes;
    using Wrap = char *(__cdecl *)(char *,int,int,char *,int *,P,int);
    auto wrap = game<Wrap>(gameEntry::wrapMovieCaption);
    clear(self);
    int &used = at<int>(self, 0x134);
    used = 0;
    for (int i = 0; i < capacity && i < *game<short *>(0x568121) && used < capacity; ++i) {
        int id = game<short *>(0x56812b)[i];
        char text[257]{};
        views::invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), id + 10000, text, 256);
        // Stage the topic before assigning rows so page padding never duplicates ownership.
        P lines[capacity]{};
        int count = 0;
        char *cursor = text;
        while (*cursor && count < capacity - used) {
            char line[258]{};
            int width = 0;
            char *next = wrap(cursor, 295, 3, line, &width, at<P>(self, 0xec), 1);
            if (!next || next <= cursor) break;
            unsigned bytes = unsigned(strlen(line)) + 1;
            P copy = views::allocate(bytes + 1);
            if (!copy) break;
            memcpy(copy, line, bytes);
            lines[count++] = copy;
            cursor = next;
        }
        int first = startRow(used, count);
        if (*cursor || first + count > capacity) {
            for (int j = 0; j < count; ++j) release(lines[j]);
            break;
        }
        while (used < first) at<int>(self, 0x344 + 4 * used++) = -1;
        for (int j = 0; j < count; ++j, ++used) {
            at<P>(self, 0x144 + 4 * used) = lines[j];
            at<int>(self, 0x344 + 4 * used) = id;
        }
    }
    at<int>(self, 0x138) = (used + rows - 1) / rows;
    // Reloading an earlier save can shorten the notebook while the panel survives.
    int &page = at<int>(self, 0x13c);
    if (page < 0 || page >= at<int>(self, 0x138)) page = 0;
}

namespace views
{
enum class FocusPoint { Center, Option, Sound };
static void tabToControl(P self, FocusPoint point)
{
    views::invoke(0x4c48f5, self, VK_TAB);
    P focus = at<P>(puzzle::manager(), 8);
    if (!focus || at<P>(focus, 0x30) != self) return;
    auto rect = at<raster::Region>(focus, 0x14);
    int type = point == FocusPoint::Center ? 0 : views::dispatch<int>(focus, 0x98);
    int x = (abs(rect.right - rect.left) + 1) / 2;
    int y = (abs(rect.bottom - rect.top) + 1) / 2;
    if (point == FocusPoint::Sound && type == 32) {
        x = 7;
        y = 9;
    } else if (point == FocusPoint::Option && (type == 32 || type == 16)) {
        x = 15;
        y = type == 32 ? 10 : 7;
    }
    views::invoke(gameEntry::positionGamePointer, puzzle::cursor(), rect.left + x, rect.top + y);
}

static void menuKey(P self, int key, unsigned owner, FocusPoint point)
{
    if (key == VK_TAB) tabToControl(self, point);
    if (key == VK_ESCAPE) {
        MenuFinish(at<P>(self, owner), nullptr, 1);
        invoke(gameEntry::endDialog, self, 0);
    }
}
}

extern "C" void __fastcall PreferencesDialogKey(P self, void *, int key)
{
    views::menuKey(self, key, 0x109, views::FocusPoint::Option);
}
