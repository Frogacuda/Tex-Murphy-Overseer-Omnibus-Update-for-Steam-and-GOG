struct ScenePanelCommand {
    unsigned char reserved[0x90];
    int mode;
    void run(unsigned char);
};
struct SceneScreen {
    unsigned char reserved[0xc0];
    ScenePanelCommand* panel;
};
struct RoomCommand { void enter(int,int,unsigned char); };
struct ChapterCommand { int load(int,int,unsigned char); };
struct ItemCommand {
    void change(int,unsigned char);
    void location(int,unsigned char);
};
struct InventoryRefresh { void update(int); };
struct PickScene { int pick(int,int); };
struct PickResult { int object, index; };
struct ScenePick { int lookup(int,int); };

extern "C" {
    extern InventoryRefresh* inventoryRefresh;
    extern unsigned char forceDisplay;
    extern PickResult lastPick;
}
void ScriptMachine::enterRoom()
{
    int room=*cursor++;
    int mode=*cursor++;
    unsigned char option=*cursor++;
    reinterpret_cast<RoomCommand*>(roomEntry)->enter(room,mode,option);
    roomEntry->mark();
    active=0;
}
void ScriptMachine::changeChapter()
{
    int chapter=*cursor++;
    unsigned char option=*cursor++;
    reinterpret_cast<ChapterCommand*>(chapterService)->load(chapter,0,option);
    active=0;
}
void ScriptMachine::runPanel()
{
    auto option=*cursor++;
    reinterpret_cast<SceneScreen*>(screenService)->panel->run(option);
    if (windowManager->exiting()) Opcode00();
}
void ScriptMachine::applyPosition()
{
    if (!reserved25) return;
    int mode=reinterpret_cast<SceneScreen*>(screenService)->panel->mode;
    if (mode==5 || mode==6) return;
    unsigned long pose[7];
    __movsd(pose,picturePose,7);
    auto* words=reinterpret_cast<short*>(pose);
    words[0]=short(coordinateX);
    words[1]=short(coordinateY);
    sceneActions->setPose(words);
    reserved25=0;
}
static __forceinline int showChanges()
{
    return forceDisplay || reinterpret_cast<FlagRecord*>(roomEntry)->hasBit2();
}
void ScriptMachine::changeInventory()
{
    int id=ReadWord();
    reinterpret_cast<ItemCommand*>(&playerStorage)->change(id,*cursor++);
    inventoryRefresh->update(showChanges());
}
void ScriptMachine::changeLocation()
{
    int id=*cursor++;
    reinterpret_cast<ItemCommand*>(&playerStorage)->location(id,*cursor++);
    reinterpret_cast<PanelSelection*>(itemPanel)->refresh(showChanges(),-1);
}
int ScenePick::lookup(int x,int y)
{
    if (!sessionRunning) return -1;
    lastPick.object=reinterpret_cast<PickScene*>(sceneActions)->pick(x,y);
    lastPick.index=lastPick.object<0 ? -1 : reinterpret_cast<WordIndex*>(scriptOptions)->indexOf(lastPick.object);
    return lastPick.index;
}
