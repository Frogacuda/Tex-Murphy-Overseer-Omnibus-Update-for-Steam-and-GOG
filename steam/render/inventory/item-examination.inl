namespace itemExamination {
using views::invoke;

static void award(int id)
{
    game<void(__cdecl *)(int)>(0x40e71f)(id);
}

extern "C" int __fastcall ApplyExamination(P self,void *)
{
    int item = at<int>(self,0x306);
    invoke(0x42fedf,self,item);
    P player = game<P>(gameSlot::profile);
    bool keep = false;
    int changes = 0;
    for (int i=0;i<4;++i) {
        int result = at<short>(self,0x30a+2*i);
        if (result==item) keep = true;
        else if (result!=-1) {
            invoke(0x44672e,player,result,1);
            ++changes;
        }
    }
    if (!keep) {
        invoke(0x44672e,player,item,2);
        ++changes;
    }
    int flag = at<short>(self,0x312);
    if (flag!=-1) game<P>(0x5677f7)[flag] = self[0x314];
    for (int i=0x315;i<=0x316;++i) {
        int topic = self[i];
        if (topic!=255 && !game<P>(0x5680a1)[topic]) invoke(0x446641,player,topic,1);
    }
    for (int i=0x317;i<=0x318;++i) {
        int destination = self[i];
        if (destination==255) continue;
        invoke(0x44692f,player,destination,1);
        invoke(gameEntry::refreshTravelView,*game<P *>(0x53b118),0,-1);
    }
    invoke(0x43027f,self);
    int score = at<short>(self,0x31c);
    if (score!=-1) award(score);
    return changes;
}

static bool usesDialog(const char *path)
{
    for (int attempt=0;attempt<3;++attempt) {
        HFILE file = _lopen(path,OF_READ);
        if (file!=HFILE_ERROR) {
            unsigned char header[8]{};
            unsigned n = _lread(file,header,sizeof header);
            _lclose(file);
            return n!=sizeof header || (header[4]==0x12 && header[5]==0xaf);
        }
        game<void(__cdecl *)(int)>(0x42aad3)(250);
    }
    return true;
}

static void examine(P self,int id)
{
    if (id==93 && !*game<P>(0x56791b)) {
        *game<P>(0x56791b) = 1;
        *game<short *>(0x56773d) += *game<P>(0x567691)==1 ? 20 : 10;
        *game<P>(0x569631) = 1;
    }
    if (!(self[0x31a]&31)) return;
    int mode = (self[0x319]&1) ? 0 : -1;
    if ((id==112 || id==114) && (*game<P>(0x567c80)&4) &&
        (game<P>(0x567c17)[id==112 ? 114 : 112]&4)) mode = 1;
    if (id==49 && (*game<P>(0x5680b9)&3)) mode = -1;
    auto dialog = [&](int detail,int animated,int page,int allow) {
        alignas(4) unsigned char window[0x2b0]{};
        invoke(0x448ec4,window);
        invoke(0x449256,window,id,detail,animated,page,self[0x319]&2,allow,int(self[0x31a]));
        invoke(0x4490c9,window);
    };
    bool animated = (self[0x31a]&self[0x31b])!=0;
    char path[MAX_PATH]{};
    if (animated) LocalExaminationPath(id,self[0x31a],path);
    if (!animated || usesDialog(path)) dialog(self[0x319]&16,animated,mode,1);
    else {
        P movie = gameAbi::slot(gameSlot::movies);
        invoke(0x496d82,movie,path,at<int>(gameAbi::slot(gameSlot::settings),0x169),0,0);
        invoke(gameEntry::closeMovie,movie,0);
        if (id==132 || id==156) dialog(0,1,0,0);
    }
    ApplyExamination(self,nullptr);
}

extern "C" int __fastcall ExamineInventoryItem(P self,void *,int id)
{
    if (invoke<int>(0x42fe29,self,id)) {
        if (!at<int>(gameAbi::slot(gameSlot::settings),0x1cc)) {
            self[0x31a] = 1;
            if (self[0x31b]) self[0x31b] = 1;
        }
        struct Action { int item, award1, award2, puzzle, mode; };
        static const Action actions[] = {
            {38,48,0,2,0}, {68,487,609,7,0}, {102,323,0,4,0},
            {109,329,0,26,1}, {110,326,0,26,0}, {111,334,0,8,0},
            {125,347,0,25,0}, {146,419,0,5,0}, {191,554,0,1,0},
            {242,139,0,7,1}, {247,419,696,5,1}
        };
        const Action *action = nullptr;
        for (auto &entry : actions) if (entry.item==id) action = &entry;
        if (action) {
            award(action->award1);
            if (action->award2) award(action->award2);
            invoke(0x4141b0,gameAbi::slot(gameSlot::script),action->puzzle,action->mode,0);
            game<P>(0x567c17)[id] |= 4;
            *game<P>(0x569631) = 1;
            if (*game<P>(0x5677f7)&1) ApplyExamination(self,nullptr);
        } else examine(self,id);
    }
    invoke(0x468693,*game<P *>(0x53f578),0);
    invoke(gameEntry::refreshInventorySlots,*game<P *>(0x53f578),0);
    return 0;
}
}
