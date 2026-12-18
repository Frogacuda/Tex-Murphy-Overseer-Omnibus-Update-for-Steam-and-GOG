#pragma once

// The view owns no resources beyond its base. Restore the derived dispatch
// table before the final base call, as the original destructors did.
struct ViewCleanup {
    const void* table;
    void closeScenePanel();
    void closePatternScreen();
    void closePanel483E05();
    void closeArchiveOwner();
    void closeArchiveList();
    void closeBitmapSurface();
    void closeWindow();
    void closeDialog();
    void closeSceneDevices();

    void finishDialog40276D();
    void finishScenePanel4169B1();
    void finishPatternScreen41A2AC();
    void finishDialog41F518();
    void finishDialog41F7B1();
    void finishDialog41FE4F();
    void finishPatternScreen422C35();
    void finishDialog42F250();
    void finishDialog446050();
    void finishScenePanel447BC1();
    void finishWindow45122F();
    void finishDialog459697();
    void finishDialog45C317();
    void finishPatternScreen45EF95();
    void finishPanel483E05468F6A();
    void finishScenePanel46E448();
    void finishPatternScreen4788EC();
    void finishPatternScreen47A684();
    void finishScenePanel47B33A();
    void finishDialog47B840();
    void finishDialog47C4FE();
    void finishDialog485272();
    void finishScenePanel48D2C1();
    void finishScenePanel490931();
    void finishScenePanel49CB9D();
    void finishArchiveReader();
    void finishArchiveStorage();
    void finishPixelSurface8();
    void finishPixelSurface32();
    void finishPixelSurface24();
    void finishPixelSurface16();
    void finishPixelSurface15();
    void finishBitmapSurface4BE2FF();
    void finishDialog();
    void finishRadio();
    void finishCheckbox();
    void finishSceneSlot();
};
