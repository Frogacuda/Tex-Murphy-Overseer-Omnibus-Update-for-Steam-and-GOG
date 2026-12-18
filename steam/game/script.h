#pragma once
// Script dispatch is indexed by the byte in each scene's program. The packed
// interpreter and the opcode numbers are shared with the other handlers.
#pragma pack(push, 1)
class PackedSceneLists;
class ScriptMachine {
    __forceinline PackedSceneLists* lists() { return reinterpret_cast<PackedSceneLists*>(this); }
    enum Action {
        Look = 1, Get = 2, Move = 4, Open = 8, Talk = 16,
        On = 32, Inventory = 64, Close = 128, Off = 256
    };

    unsigned char active, stopped, queryingActions;
    unsigned short action, availableActions;
    unsigned selector;
    unsigned char reserved0B[4], nesting;
    unsigned char *program, *cursor, *savedCursor;
    unsigned char reserved1C[7], predicate, scriptOption;
    unsigned char reserved25;
    int coordinateX, coordinateY;
    unsigned char reserved2E[0x98a - 0x2e];
    short song;
    unsigned char option98C;

    // Branch operands are little-endian byte offsets from the program base.
    // Their addresses need not be aligned.
    __forceinline unsigned short operand() const
    {
        return static_cast<unsigned short>(cursor[0] | (cursor[1] << 8));
    }

    __forceinline void jump() { cursor = program + operand(); }

    __forceinline void branchIf(bool taken)
    {
        if (taken) jump();
        else cursor += 2;
    }

public:
    void addProfileByte();
    void setProfileByte();
    void branchProfileDifferent();
    void branchProfileEqual();
    void branchWithinRadius();
    void delayMusicBranch();
    void enterRoom();
    void changeChapter();
    void runPanel();
    void applyPosition();
    void changeInventory();
    void changeLocation();
    void Opcode4B();
    void skipRegion();
    void Opcode67();
    void branchAboveHeight();
    void branchMaskedFlags();
    void branchCodeEqual();
    void checkpoint();
    void Opcode9F();
    void stashItems();
    void Opcode86();
    void Opcode1D();
    void updateChapter();
    void limitHeight();
    void raiseHeight();
    void Opcode5E();
    void branchFlagSet();
    void Opcode2E();
    void Opcode5C();
    void Opcode5D();
    void Opcode42();
    void storeUnlockedFlags();
    void storeUnlockedValue();
    void awardModeScore();
    void chooseMusicGroup();
    void queueMusicBranch();
    void startMusicBranch();
    unsigned char* ReadAddress();
    short ReadSignedWord();
    unsigned short ReadWord();
    void skipSelectorAndJump();
    void dispatch(unsigned, int, int);
    void Opcode53();
    void OpcodeA6();
    void readMoveRegion();
    void dispatchDefault();
    void clearSceneFlag();
    void setSceneFlag();
    void beginSceneObject();
    void endSceneObject();
    void Opcode90();
    void Opcode7D();
    void Opcode40();
    void Opcode45();
    void Opcode44();
    void setLevel();
    void setInterval();
    void setValue();
    void setMidpoint();
    void branchOnValue();
    void branchInRange();
    void branchWrapped();
    void branchAboveObjectHeight();
    void branchInBox();
    void lowerCeiling();
    void lowerScene();
    void raiseScene();
    void resetItemChannels();
    void setPose();
    void branchInsideRectangle();
    void dispatchSceneAction();
    void applyMusicSection();
    void readSceneStatus();
    void setChannel();
    void branchOnObject();
    void branchOnFrame();
    void branchOnPlayback();
    void configureTrack();
    void setTrackPair();
    void stopTrack();
    void branchByteEqual();
    void branchByteDifferent();
    void branchByteGreater();
    void branchByteLess();
    void addByte();
    void setByteBits();
    void Opcode0C();
    void branchWordEqual();
    void Opcode3D();
    void Opcode82();
    void randomByte();
    void addBalance();
    void subtractBalance();
    void clearBalance();
    void addScore();
    void Opcode28();
    void Opcode8B();
    void OpcodeA0();
    void OpcodeA1();
    void Opcode00();
    void Opcode01();
    void Opcode03();
    void Opcode04();
    void Opcode05();
    void Opcode06();
    void Opcode07();
    void Opcode08();
    void Opcode09();
    void Opcode0A();
    void Opcode0E();
    void Opcode12();
    void Opcode19();
    void Opcode1C();
    void Opcode21();
    void Opcode2A();
    void Opcode2C();
    void selectAction(int);
    void branchWhilePlaying();
    void loadMusic();
    void Opcode57();
    void Opcode56();
    void Opcode58();
    void Opcode59();
    void Opcode47();
    void Opcode4C();
    void Opcode35();
    void Opcode30();
    void Opcode31();
    void Opcode32();
    void Opcode33();
    void Opcode36();
    void Opcode38();
    void Opcode39();
    void Opcode3B();
    void Opcode41();
    void Opcode43();
    void Opcode46();
    void Opcode4F();
    void Opcode50();
    void Opcode51();
    void Opcode52();
    void Opcode5B();
    void Opcode63();
    void Opcode6B();
    void Opcode6C();
    void Opcode6D();
    void Opcode6E();
    void Opcode73();
    void Opcode74();
    void Opcode7F();
    void Opcode83();
    void Opcode89();
    void Opcode8A();
    void Opcode8E();
    void Opcode91();
    void OpcodeA3();
    void OpcodeA8();
};
#pragma pack(pop)

extern "C" int SongFinished();
extern "C" void LoadSongNumber(int song);
extern "C" void PauseSong();
extern "C" void StartSong();
extern "C" void ResumeSong();
extern "C" void ReleaseSong();
extern "C" void runSceneService();
extern "C" void playScriptCue(int cue);
extern "C" void scheduleScriptEvent(int duration, int mode);

class SceneActions {
public:
    int defaultAction(int);
    void objectPoint(int, short*);
    int objectValue(int);
    void setPose(short*);
    void drawRoom(int, int);
    void setFlag(int index, int flag);
    void beginObject(int index);
    void endObject(int index);
    void selectObject(int index);
    void enableObject(int index);
    void disableObject(int index);
    void refresh();
    int level(int index);
    void setLevel(int index, int value);
    void setInterval(int index, int value);
    void setValue(int index, int value);
    int testObject(int index);
    int frame(int index);
    int testPlayback(int index);
    void setTrackValue(int index, int value);
    void updateTrack(int index);
    void setTrackPair(int index, int value);
    void stopTrack(int index);
    int readPoint(void* point);
    void applyPoint(void* point);
    int setThird(short value);
    int setSecond(short value);
    int setFirst(short value);
};
class ObjectService {
public:
    void reset();
    void pauseAll();
    void control9();
    void resumeAll();
};
class ScreenService { public: void poll(int); void show(int); };
extern "C" {
    extern SceneActions* sceneActions;
    extern ObjectService* objectService;
    extern ScreenService* screenService;
    extern unsigned char savedScenePoint[32];
}
