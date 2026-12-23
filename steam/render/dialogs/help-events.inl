namespace helpEvents {
using views::invoke;
using views::dispatch;
static P archive() { return gameAbi::slot(gameSlot::packReader); }
static P history() { return gameAbi::slot(gameSlot::helpHistory); }
static P child(P panel, int id) { return invoke<P>(gameEntry::dialogItem, panel, id); }
static P allocate(unsigned size) { return game<P(__cdecl *)(unsigned)>(0x424b65)(size); }
static void release(P p) { game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(p); }

extern "C" void __fastcall InitHelpSearch(P self, void *)
{
    P edit = at<P>(self, 0x101) = child(self, 0x803);
    P list = at<P>(self, 0x105) = child(self, 0x804);
    int count = at<int>(history(), 15);
    for (int id = 500; id < count; ++id) {
        char text[257]{};
        if (!invoke<int>(0x42162f, history(), id, text)) continue;
        char *context = nullptr;
        for (char *word = strtok_s(text, game<char *>(0x53af74), &context); word;
             word = strtok_s(nullptr, game<char *>(0x53af78), &context)) {
            int index = invoke<int>(gameEntry::addListRow, list, word, 0);
            invoke(0x4e5322, list, index, id);
        }
    }
    P query = game<P>(0x53ae70);
    if (*query) {
        int row = invoke<int>(0x4e5174, list, query);
        if (row >= 0) {
            invoke(gameEntry::chooseRow, list, row);
            invoke(0x4e4978, list, row);
            invoke(0x4cfa2f, edit, query, 1);
        }
    } else if (invoke<int>(0x4e54fe, list)) invoke(gameEntry::chooseRow, list, 0);
    dispatch(list, 0xac);
    dispatch(edit, 0xac);
}

extern "C" void __fastcall HelpSearchAction(P self, void *, P control, int event)
{
    P list = at<P>(self, 0x105);
    int &topic = at<int>(self, 0x10d);
    switch (at<int>(control, 0x24)) {
    case 2: invoke(gameEntry::endDialog, self, -1); break;
    case 0x803:
        if (event == 601) {
            char text[65]{};
            invoke(0x4cf9c1, at<P>(self, 0x101), text, 64);
            int row = invoke<int>(0x4e5092, list, text);
            if (row < 0) {
                topic = -1;
                invoke(gameEntry::chooseRow, list, -1);
                return;
            }
            topic = invoke<int>(0x4e5370, list, row);
            invoke(gameEntry::chooseRow, list, row);
            invoke(0x4e4978, list, row);
        }
        break;
    case 0x804:
    case 0x806: {
        // OK can be pressed without a change notification or after a failed search.
        int row = invoke<int>(gameEntry::currentSelection, list);
        if (row < 0 || row >= invoke<int>(0x4e54fe, list)) {
            topic = -1;
            return;
        }
        topic = invoke<int>(0x4e5370, list, row);
        if (at<int>(control, 0x24) == 0x804 && event != 502) return;
        invoke(0x4e5439, list, row, game<P>(0x53ae70), 256);
        invoke(gameEntry::endDialog, self, topic);
        break;
    }
    }
}

extern "C" P __fastcall LoadHelpRecord(P self, void *, int id)
{
    P offsets = at<P>(self, 0x116);
    if (!offsets || unsigned(id) >= at<unsigned>(self, 15)) return nullptr;
    int offset = at<int>(offsets, id*4);
    P file = at<P>(self, 0);
    // Empty directory slots are normal. Keep the displayed topic alive
    // until both the replacement header and text have been read.
    unsigned char header[0x108];
    if (offset < 0 || invoke<int>(gameEntry::seekStream, archive(), file, offset, 0) == -1 ||
        invoke<int>(gameEntry::readStream, archive(), file, header, int(sizeof header)) != sizeof header) return nullptr;
    int type = at<unsigned short>(header, 6);
    if (type < 1 || type > 3) return nullptr;
    int bytes = at<unsigned short>(header, 4);
    if (!bytes || invoke<int>(gameEntry::seekStream, archive(), file, at<int>(header, 0), 0) == -1) return nullptr;
    P text = allocate(bytes+1);
    if (!text) return nullptr;
    if (invoke<int>(gameEntry::readStream, archive(), file, text, bytes) != bytes) {
        release(text);
        return nullptr;
    }
    text[bytes] = 0;
    P &body = at<P>(self, 0x222);
    if (body) release(body);
    body = text;
    memcpy(self+0x11a, header, sizeof header);
    self[0x221] = 0;
    if (const char *translated=translation::help(id,false)) {
        int size=int(strlen(translated))+1;
        if (P copy=allocate(size)) {
            memcpy(copy,translated,size);
            release(body);
            body=copy;
            at<unsigned short>(self,0x11e)=static_cast<unsigned short>(size);
        }
    }
    if (const char *title=translation::help(id,true))
        memcpy(self+0x122,title,strlen(title)+1);
    // Subsequent title reads use the same tokenizer state.
    game<P(__cdecl *)(P,P)>(0x519150)(self+0x122, game<P>(0x53af98));
    return body;
}

static bool selectPage(P self, int id)
{
    if (!LoadHelpRecord(history(), nullptr, id)) return false;
    at<int>(self, 0x116) = id;
    P list = at<P>(self, 0x105);
    int type = invoke<int>(0x421740, history());
    if (type == 3) {
        at<P>(self, 0x109) = invoke<P>(0x421703, history());
        return true;
    }
    if (type != 1 && type != 2) return false;
    invoke(0x44d53f, list);
    P title = at<P>(self, 0x109) = invoke<P>(0x421703, history());
    dispatch(self, 0xc8, title, 0);
    P text = at<P>(self, 0x10d) = invoke<P>(0x421721, history());
    invoke(0x44d120, list, text);
    invoke(0x44d572, list);
    if (type == 2) {
        dispatch(self, 0xa8, 1);
        panelCommands::playClip(reinterpret_cast<const char *>(title),
                                at<int>(gameAbi::slot(gameSlot::settings), 0x169), false, true);
        for (int drain : {0x42a82a, 0x42a89e}) game<void(__cdecl *)(P)>(drain)(*game<P *>(0x53e830));
        dispatch(self, 0xa4);
    }
    return true;
}

extern "C" void __fastcall SelectHelpRecord(P self, void *, int id)
{
    selectPage(self, id);
}

extern "C" int __fastcall ShowHelpRecord(P self, void *, P parent, int id)
{
    game<void(__cdecl *)()>(0x40921f)();
    auto finish = [](int result) {
        game<void(__cdecl *)()>(0x409285)();
        return result;
    };
    bool ready = self[0x226] || invoke<int>(0x421124, self);
    if (!ready || !LoadHelpRecord(self, nullptr, id)) {
        if (ready) invoke(0x421206, self);
        P resources = gameAbi::slot(gameSlot::resources);
        P caption = invoke<P>(gameEntry::lookupGameString, resources, 15000);
        invoke(gameEntry::windowMessageDialog, parent, invoke<P>(gameEntry::lookupGameString, resources, ready ? 15002 : 15001), caption, 2);
        return finish(0);
    }
    P memory = allocate(0x11e);
    if (!memory) {
        invoke(0x421206, self);
        return finish(0);
    }
    invoke(0x421764, self, id);
    invoke(gameEntry::closeMovie, gameAbi::slot(gameSlot::movies), 1);
    P title = invoke<P>(0x421703, self);
    P text = invoke<P>(0x421721, self);
    P dialog = invoke<P>(0x41ffe6, memory, parent, invoke<int>(0x421740, self), text, title);
    FilmMenuModal(dialog);
    dispatch(parent, 0xac);
    dispatch(dialog, 0x9c, 1);
    invoke(0x421206, self);
    return finish(1);
}

extern "C" void __fastcall InitTextOptions(P self, void *)
{
    sceneEvents::center(self);
    P label = child(self, 0x7f1);
    int length = game<int(__cdecl *)(int,int)>(0x48fe62)(7100, -1)+1;
    if (length > 0) {
        if (P text = allocate(length)) {
            int copied = 0;
            game<void(__cdecl *)(int,int,P,int,int *)>(0x48fd30)(7100, -1, text, length, &copied);
            dispatch(label, 0xc8, text, 0);
            release(text);
        }
    }
    dispatch(child(self, 0x7d8), 0xc8, self+0x101, 0);
    invoke(0x4d619c, child(self, 0x961), 1);
    invoke(0x4d619c, child(self, 0x962), 0);
    game<void(__cdecl *)(P,P)>(0x41f33f)(self, game<P>(0x53b8c0));
}

extern "C" void __fastcall JournalHintTimer(P self, void *, int id)
{
    if (id != 21) return invoke(0x406fc2, self, id);
    invoke(gameEntry::killTimer, puzzle::manager(), 21, self);
    at<int>(self, 0x12c) = 0;
    int x = 0, y = 0;
    invoke(gameEntry::readCursorPosition, puzzle::cursor(), &x, &y);
    char label[61]{};
    invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), at<int>(self, 0x128)+5000, label, 60);
    P &hint = at<P>(self, 0x130);
    if (hint) dispatch(hint, 0x9c, 1);
    hint = nullptr;
    P panel = at<P>(self, 0xf8);
    if (at<int>(panel, 0x18) < y+51 && at<int>(panel, 0x1c) >= x+16)
        x = at<int>(panel, 0x1c)-12;
    if (P memory = allocate(0x90))
        hint = invoke<P>(0x447500, memory, self, x-8, y+24, x+16, y+24, label);
}

extern "C" void __fastcall InitNoteEntry(P self, void *)
{
    game<void(__cdecl *)(P,P)>(0x41f33f)(self, game<P>(0x540ec8));
    P list = at<P>(self, 0x101) = child(self, 0x7f4);
    P memory = allocate(8);
    at<P>(self, 0x105) = memory ? invoke<P>(0x4e95c0, memory, list) : nullptr;
    P button = at<P>(self, 0x111) = child(self, 0x7f7);
    dispatch(button, 0xac);
    P edit = at<P>(self, 0x109) = child(self, 0x7f3);
    at<int>(edit, 0x88) = 80;
    invoke(0x4cfa2f, edit, *game<P *>(0x540eac), 1);
    dispatch(edit, 0xac);
    P caption = at<P>(self, 0x10d) = child(self, 0x7f6);
    at<int>(self, 0x115) = 2;
    dispatch(caption, 0xc8, *game<P *>(0x540eb0), 0);
}

extern "C" void __fastcall NoteEntryAction(P self, void *, P control, int)
{
    if (at<int>(control, 0x24) == 0x7f7) return game<void(__cdecl *)()>(0x49c935)();
    if (at<int>(control, 0x24) != 0x7f5) return;
    P edit = at<P>(self, 0x109);
    char text[81]{};
    invoke(0x4cf9c1, edit, text, 80);
    invoke(0x4cfc01, edit);
    dispatch(edit, 0xac);
    if (*text) {
        char line[256]{};
        _snprintf_s(line, _TRUNCATE, *game<char **>(0x540ea8), game<char *>(0x567631), text);
        invoke(0x49c519, self, line, 0);
    }
}
}
