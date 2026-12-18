#include "view-cleanup.h"

extern "C" {
    extern unsigned char tableDialog40276D[];
    extern unsigned char tableScenePanel4169B1[];
    extern unsigned char tablePatternScreen41A2AC[];
    extern unsigned char tableDialog41F518[];
    extern unsigned char tableDialog41F7B1[];
    extern unsigned char tableDialog41FE4F[];
    extern unsigned char tablePatternScreen422C35[];
    extern unsigned char tableDialog42F250[];
    extern unsigned char tableScenePanel447BC1[];
    extern unsigned char tableWindow45122F[];
    extern unsigned char tableDialog459697[];
    extern unsigned char tableDialog45C317[];
    extern unsigned char tablePatternScreen45EF95[];
    extern unsigned char tablePanel483E05468F6A[];
    extern unsigned char tableScenePanel46E448[];
    extern unsigned char tablePatternScreen4788EC[];
    extern unsigned char tablePatternScreen47A684[];
    extern unsigned char tableScenePanel47B33A[];
    extern unsigned char tableDialog47B840[];
    extern unsigned char tableDialog47C4FE[];
    extern unsigned char tableDialog485272[];
    extern unsigned char tableScenePanel48D2C1[];
    extern unsigned char tableScenePanel490931[];
    extern unsigned char tableScenePanel49CB9D[];
    extern unsigned char tablePixelSurface8[];
    extern unsigned char tablePixelSurface32[];
    extern unsigned char tablePixelSurface24[];
    extern unsigned char tablePixelSurface16[];
    extern unsigned char tablePixelSurface15[];
    extern unsigned char tableBitmapSurface4BE2FF[];
    extern unsigned char tableDialog[];
    extern unsigned char tableRadio[];
    extern unsigned char tableCheckbox[];
}

void ViewCleanup::finishDialog40276D() { table = tableDialog40276D; closeDialog(); }
void ViewCleanup::finishScenePanel4169B1() { table = tableScenePanel4169B1; closeScenePanel(); }
void ViewCleanup::finishPatternScreen41A2AC() { table = tablePatternScreen41A2AC; closePatternScreen(); }
void ViewCleanup::finishDialog41F518() { table = tableDialog41F518; closeDialog(); }
void ViewCleanup::finishDialog41F7B1() { table = tableDialog41F7B1; closeDialog(); }
void ViewCleanup::finishDialog41FE4F() { table = tableDialog41FE4F; closeDialog(); }
void ViewCleanup::finishPatternScreen422C35() { table = tablePatternScreen422C35; closePatternScreen(); }
void ViewCleanup::finishDialog42F250() { table = tableDialog42F250; closeDialog(); }
void ViewCleanup::finishDialog446050() { closeDialog(); }
void ViewCleanup::finishScenePanel447BC1() { table = tableScenePanel447BC1; closeScenePanel(); }
void ViewCleanup::finishWindow45122F() { table = tableWindow45122F; closeWindow(); }
void ViewCleanup::finishDialog459697() { table = tableDialog459697; closeDialog(); }
void ViewCleanup::finishDialog45C317() { table = tableDialog45C317; closeDialog(); }
void ViewCleanup::finishPatternScreen45EF95() { table = tablePatternScreen45EF95; closePatternScreen(); }
void ViewCleanup::finishPanel483E05468F6A() { table = tablePanel483E05468F6A; closePanel483E05(); }
void ViewCleanup::finishScenePanel46E448() { table = tableScenePanel46E448; closeScenePanel(); }
void ViewCleanup::finishPatternScreen4788EC() { table = tablePatternScreen4788EC; closePatternScreen(); }
void ViewCleanup::finishPatternScreen47A684() { table = tablePatternScreen47A684; closePatternScreen(); }
void ViewCleanup::finishScenePanel47B33A() { table = tableScenePanel47B33A; closeScenePanel(); }
void ViewCleanup::finishDialog47B840() { table = tableDialog47B840; closeDialog(); }
void ViewCleanup::finishDialog47C4FE() { table = tableDialog47C4FE; closeDialog(); }
void ViewCleanup::finishDialog485272() { table = tableDialog485272; closeDialog(); }
void ViewCleanup::finishScenePanel48D2C1() { table = tableScenePanel48D2C1; closeScenePanel(); }
void ViewCleanup::finishScenePanel490931() { table = tableScenePanel490931; closeScenePanel(); }
void ViewCleanup::finishScenePanel49CB9D() { table = tableScenePanel49CB9D; closeScenePanel(); }
void ViewCleanup::finishArchiveReader() { closeArchiveOwner(); }
void ViewCleanup::finishArchiveStorage() { closeArchiveList(); }
void ViewCleanup::finishPixelSurface8() { table = tablePixelSurface8; closeBitmapSurface(); }
void ViewCleanup::finishPixelSurface32() { table = tablePixelSurface32; closeBitmapSurface(); }
void ViewCleanup::finishPixelSurface24() { table = tablePixelSurface24; closeBitmapSurface(); }
void ViewCleanup::finishPixelSurface16() { table = tablePixelSurface16; closeBitmapSurface(); }
void ViewCleanup::finishPixelSurface15() { table = tablePixelSurface15; closeBitmapSurface(); }
void ViewCleanup::finishBitmapSurface4BE2FF() { table = tableBitmapSurface4BE2FF; closeBitmapSurface(); }
void ViewCleanup::finishDialog() { table = tableDialog; closeWindow(); }
void ViewCleanup::finishRadio() { table = tableRadio; closeWindow(); }
void ViewCleanup::finishCheckbox() { table = tableCheckbox; closeWindow(); }
void ViewCleanup::finishSceneSlot() { closeSceneDevices(); }
