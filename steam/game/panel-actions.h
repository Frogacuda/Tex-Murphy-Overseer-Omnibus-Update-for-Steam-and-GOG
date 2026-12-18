#pragma once

#pragma pack(push, 1)
struct PanelForwarder {
    void process(unsigned);
    void forward(unsigned);
    void update();
    void refreshState();
};

struct FocusActions {
    char reserved[0xc9f];
    unsigned char flags;
    void restoreFocus();
    void paintName();
    void redrawBoard();
    void restoreName();
    void restoreBoard();
};

struct CellActions {
    char reserved[0x4e3];
    unsigned char cells[8];
    void refresh(int);
    void resetCells(unsigned);
};

struct BoardScale {
    char reserved[0x53c];
    int size;
    void initializeBoard();
    void scaleBoard();
};

struct PuzzleSnapshot {
    char reserved[0x10b4];
    unsigned* destination;
    void prepareSave();
    void savePiece();
    void saveDial();
};

struct SceneRefresh {
    char reserved[0x550];
    int bounds[4];
    void refreshArea(int, int, int, int);
    void refreshScene(unsigned);
};

struct PanelLabel {
    void drawLabel(unsigned);
};

struct LabelActions {
    char reserved[0x199];
    PanelLabel label;
    void onLabel(unsigned);
};

struct PoseActions {
    void drawSprite(unsigned);
    void setPose(unsigned, int);
    void activate(unsigned);
    void deactivate(unsigned);
    void enterPose(unsigned);
};

struct ChannelBank {
    void resetChannel(int);
    void resetChannels();
};

struct CameraActions {
    char reserved[0x90];
    float position[3];
    void updateCamera();
    void setCamera(float, float, float);
};

struct ToggleActions {
    char reserved[0x10d];
    unsigned char flags;
    unsigned toggleResult();
    unsigned toggle(unsigned);
};

struct PuzzleRows {
    char reserved[0x53c];
    int count;
    void processRow(int);
    void processRows();
};
#pragma pack(pop)
