// Adapter slots in the shared data section.
bind("AfterWorld");
bind("Caption");
bind("CaptionMove");
bind("LookCenter");
bind("TitleBackdrop");
bind("Backdrop");
bind("Scan");
bind("TrackDuration");
bind("TrackPlay");
bind("TrackUpdate");
bind("RasterCreate");
bind("RasterDestroy");
bind("DrawRuns");
bind("ClipOpen");
bind("ClipReopen");
bind("ClipClose");
bind("ClipRun");
bind("ClipPause");
bind("ClipPlayAt");
bind("ClipDone");
bind("ClipFrame");
bind("ClipTime");
bind("ClipRect");
bind("ClipVolume");
bind("ClipWindow");
bind("Noop");
bind("MediaSetup");
bind("SpriteShadow");
bind("AdvancedHelp");
bind("MoviesHelp");
bind("BasicHelp");
bind("AudioHelp");
bind("VideoInit");
bind("Video");
bind("ReleaseCanvas");
bind("BindCanvas");
bind("Option");
bind("BeginCanvas");
bind("EndCanvas");
bind("Caps");
bind("CanvasActivate");
bind("CanvasMode");
bind("Mode");
bind("Primary");
bind("Back");
bind("Flip");
bind("Camera");
bind("Init");
bind("Bits");
bind("Filter");
bind("Begin");
bind("Draw");
bind("InventoryHit");
bind("Present");
bind("Register");
bind("ClearMaps");
bind("Memory");
bind("Indices");
bind("Refresh");
bind("Palette");
bind("Slot");
bind("Replace");
bind("GetPoint");
bind("SetPoint");

// Scene and speech queues.
jump(0x4f3214, "QueueScene");
jump(0x4f33d6, "QueueSpeech");

retire(0x52f248, 0x52f2c0); // software dispatch
retire(0x530528, 0x530550); // parser unwind records
// One JPEG loader owns marker dispatch, block expansion and color conversion.
jump(0x4ee2d0, "LoadJpegImage");
// Decode directly into the destination bitmap in GIF pass order.
jump(0x4db303, "LoadGifImage");
// Local mixer session and its two original constructor unwind actions.
retire(0x533518, 0x533548);
jump(0x4f15c0, "OpenSession");
jump(0x4f1bee, "CloseSession");
jump(0x4f2e28, "OpenProfiles");
retire(0x52f040, 0x52f050); // legacy audio identifiers
retire(0x52f060, 0x52f070); // legacy audio identifiers
retire(0x52f070, 0x52f080); // legacy audio identifiers
retire(0x52f0a0, 0x52f0b0); // legacy audio identifiers
retire(0x52f0c0, 0x52f0d0); // legacy audio identifiers
retire(0x52f0d0, 0x52f0e0); // legacy audio identifiers

// The score implementation has the same stdcall boundary as the original
// entry points. No intermediate sound-driver dispatch table is needed.
auto musicEntry=[&](U first,U end,string name,U bytes){
    CHECK(end>=first+5 && musicStack.at(name)==bytes);
    retire(first,end);
    jump(first,name);
};
#include "MusicEntries.inc"

retire(0x5411a0, 0x541f8c); // dynamic sound lookup
retire(0x541fb0, 0x541fbc); // SOS library name
// Unreferenced destructors and their private unwind records.
retire(0x5335c0, 0x5335e8);
retire(0x5339a0, 0x5339c8);
retire(0x5339f0, 0x533a18);
// Unreferenced constructors and their private unwind records.
retire(0x531408, 0x531430);
retire(0x533598, 0x5335c0);
retire(0x533978, 0x5339a0);
// Unused entry points and their private unwind records.
retire(0x530578, 0x5305a0);
retire(0x530b48, 0x530b70);
retire(0x530e68, 0x530e90);
retire(0x5324b0, 0x5324d8);
retire(0x532528, 0x532550);
retire(0x532668, 0x532690);
retire(0x532780, 0x5327a8);
retire(0x5328e8, 0x532910);
retire(0x532a28, 0x532a50);
retire(0x532b18, 0x532b40);
retire(0x532b40, 0x532b68);
retire(0x532b68, 0x532b90);
retire(0x5333a0, 0x5333c8);
retire(0x533950, 0x533978);
retire(0x5339c8, 0x5339f0);
// Former private factories and their exception cleanup tables.
retire(0x530b70, 0x530b98);
retire(0x531cb8, 0x531ce8);
retire(0x532428, 0x532460);
retire(0x533a18, 0x533a40);
// Linear animation frames no longer use global cursors or row dispatch tables.
retire(0x561ba6, 0x561c26);
jump(0x5169bd, "ReadAnimationFrame");
// The client passes the original INI path. The settings service
// decides whether this belongs to the current user or a game resource.
jump(0x44b870, "ReadProfileNumber");
jump(0x44b953, "ProfileString");
jump(0x44b981, "ProfileWrite");
jump(0x44b9a7, "WriteProfileNumber");
jump(0x44ba24, "ReadProfileOption");
jump(0x44bc20, "WriteProfileHex");
jump(0x44bc73, "FlushSettings");

// Direct calls and jumps. Resolve native targets from the current linker map.
jump(0x45ae63, "LocalVolumes");
jump(0x49ef6d, "CloseArchive");
jump(0x49f06d, "DeleteArchive");
jump(0x43fc0d, "DragShow");
jump(0x43fd55, "DragMove");

// Mixer operations take the playback lock at the public entry point.
jump(0x4f1f54, "PrepareRoom");
jump(0x4f21de, "PrepareSpeech");
jump(0x4f24af, "StartCue");
jump(0x4f266d, "ResetCue");
jump(0x4f28c4, "PauseAllCues");
jump(0x4f2904, "ResumeAllCues");
jump(0x4f2944, "StopAllCues");
jump(0x4f2a74, "PlaceListener");
jump(0x4f2b1f, "MasterGain");
jump(0x4f2cee, "CueGain");
discardUnwind(0x530b00, 0x44462f, 0x44492b);
discardUnwind(0x52fda0, 0x40d810, 0x40da3f);
discardUnwind(0x5313e0, 0x468184, 0x4682f9);
jump(0x446eba, "ScriptClock");
jump(0x4eda63, "SetWindowClock");
jump(0x4edd4d, "PauseWindowClock");

// Function pointers and indirect service calls.
slot(0x40d79c, "AdvancedHelp");
slot(0x415fae, "VideoInit");
slot(0x4166dc, "MoviesHelp");
slot(0x436067, "ClipOpen");
slot(0x436320, "ClipReopen");
slot(0x436487, "ClipClose");
slot(0x4369a1, "ClipRun");
slot(0x436aee, "ClipPause");
slot(0x436b9d, "ClipRun");
slot(0x436f31, "ClipPlayAt");
slot(0x437036, "ClipPlayAt");
slot(0x43713a, "ClipPause");
slot(0x4371e9, "ClipDone");
slot(0x4372c4, "ClipFrame");
slot(0x43749d, "ClipTime");
slot(0x4376d0, "ClipRect");
slot(0x43776b, "ClipRect");
slot(0x4378a5, "ClipVolume");
slot(0x437c33, "ClipWindow");
slot(0x43f527, "InventoryHit");
slot(0x462fb2, "Caps");
slot(0x47d15a, "BasicHelp");
slot(0x4871bd, "SpriteShadow");
slot(0x496952, "MediaSetup");
slot(0x49a8d4, "AudioHelp");
slot(0x4ad44e, "BeginCanvas");
slot(0x4ad514, "EndCanvas");
slot(0x4e690a, "Video");
slot(0x4e6b20, "CanvasActivate");
slot(0x4e6c0b, "CanvasMode");
slot(0x4e6ce2, "Mode");
slot(0x4e6e2b, "Primary");
slot(0x4e708a, "Back");
slot(0x4e798a, "BindCanvas");
slot(0x4e7b9b, "BindCanvas");
slot(0x4e7c60, "ReleaseCanvas");
slot(0x4e7e6f, "Noop");
slot(0x4e7ee6, "Noop");
slot(0x4e7f99, "Flip");
slot(0x4e80a3, "Option");
slot(0x4e83e8, "Back");
slot(0x500dc2, "RasterCreate");
slot(0x501057, "RasterDestroy");
slot(0x5012b3, "Init");
slot(0x502428, "Noop");
slot(0x5024f7, "Memory");
slot(0x50251e, "Memory");
slot(0x50270a, "Option");
slot(0x5027cd, "Option");
slot(0x502840, "Filter");
slot(0x502946, "Begin");
slot(0x502f7a, "Option");
slot(0x502fb6, "DrawRuns");
slot(0x5031b9, "Draw");
slot(0x5038e2, "Present");
slot(0x5038f2, "Scan");
slot(0x503902, "Caption");
slot(0x503912, "CaptionMove");
slot(0x503922, "LookCenter");
slot(0x503932, "Backdrop");
slot(0x503942, "TitleBackdrop");
slot(0x503a67, "Register");
slot(0x505745, "ClearMaps");
slot(0x505ebe, "Indices");
slot(0x50608f, "Refresh");
slot(0x5061a1, "Palette");
slot(0x506318, "Slot");
slot(0x5063b5, "Replace");
slot(0x506699, "Noop");
slot(0x506f92, "Bits");
slot(0x50e4ba, "Camera");
slot(0x513d76, "TrackDuration");
slot(0x513e35, "TrackPlay");
slot(0x513fe1, "TrackUpdate");
pointer(0x52ad9c, "RoomRightDown");
pointer(0x52ada0, "RoomRightUp");
pointer(0x52adb4, "RoomPointer");
pointer(0x52c34c, "KeysHelp");
pointer(0x52c350, "KeysCommand");
pointer(0x52c414, "KeysInit");

// Compatibility entries and constants, with expected input bytes.
edit(0x40d79a, "0000", "ff25");
edit(0x415fac, "0000", "ff25");
edit(0x4166da, "0000", "ff25");
edit(0x42a124, "00", "c3");
edit(0x42a610, "00", "c3");
edit(0x436065, "0000", "ff25");
edit(0x43631e, "0000", "ff25");
edit(0x436485, "0000", "ff25");
edit(0x43699f, "0000", "ff25");
edit(0x436aec, "0000", "ff25");
edit(0x436b9b, "0000", "ff25");
edit(0x436f2f, "0000", "ff25");
edit(0x437034, "0000", "ff25");
edit(0x437138, "0000", "ff25");
edit(0x4371e7, "0000", "ff25");
edit(0x4372c2, "0000", "ff25");
edit(0x43749b, "0000", "ff25");
edit(0x4376ce, "0000", "ff25");
edit(0x437769, "0000", "ff25");
edit(0x4378a3, "0000", "ff25");
edit(0x437c31, "0000", "ff25");
edit(0x43f525, "0000", "ff25");
edit(0x43fe7d, "00", "c3");
edit(0x43fff1, "00", "c3");
discardUnwind(0x530ab0, 0x444094, 0x444153);
edit(0x462fb0, "0000", "ff25");
edit(0x47d158, "0000", "ff25");
edit(0x4871bb, "0000", "ff25");
edit(0x496950, "0000", "ff25");
edit(0x49a8d2, "0000", "ff25");

edit(0x49daf5, "000000", "31c0c3");
edit(0x4ad44c, "0000", "ff25");
edit(0x4ad512, "0000", "ff25");
edit(0x4e6908, "0000", "ff25");
edit(0x4e6b1e, "0000", "ff25");
edit(0x4e6c09, "0000", "ff25");
edit(0x4e6ce0, "0000", "ff25");
edit(0x4e6e29, "0000", "ff25");
edit(0x4e7088, "0000", "ff25");
edit(0x4e7988, "0000", "ff25");
edit(0x4e7b99, "0000", "ff25");
edit(0x4e7c5e, "0000", "ff25");
edit(0x4e7e6d, "0000", "ff25");
edit(0x4e7ee4, "0000", "ff25");
edit(0x4e7f97, "0000", "ff25");
edit(0x4e80a1, "0000", "ff25");
edit(0x4e83e6, "0000", "ff25");
edit(0x500dc0, "0000", "ff25");
edit(0x501055, "0000", "ff25");
edit(0x5012b1, "0000", "ff25");
edit(0x502426, "0000", "ff25");
edit(0x5024f5, "0000", "ff25");
edit(0x50251c, "0000", "ff25");
edit(0x502708, "0000", "ff25");
edit(0x5027cb, "0000", "ff25");
edit(0x50283e, "0000", "ff25");
edit(0x502944, "0000", "ff25");
edit(0x502f78, "0000", "ff25");
edit(0x502fb4, "0000", "ff25");
edit(0x5031b7, "0000", "ff25");
edit(0x5038e0, "0000", "ff25");
edit(0x5038f0, "0000", "ff25");
edit(0x503900, "0000", "ff25");
edit(0x503910, "0000", "ff25");
edit(0x503920, "0000", "ff25");
edit(0x503930, "0000", "ff25");
edit(0x503940, "0000", "ff25");
edit(0x503a65, "0000", "ff25");
edit(0x505743, "0000", "ff25");
edit(0x505ebc, "0000", "ff25");
edit(0x50608d, "0000", "ff25");
edit(0x50619f, "0000", "ff25");
edit(0x506316, "0000", "ff25");
edit(0x5063b3, "0000", "ff25");
edit(0x506697, "0000", "ff25");
edit(0x506f90, "0000", "ff25");
edit(0x50e4b8, "0000", "ff25");
edit(0x513d74, "0000", "ff25");
edit(0x513e33, "0000", "ff25");
edit(0x513fdf, "0000", "ff25");
edit(0x52a8a8, "5b6341", "90c240");
edit(0x52ca00, "410b47", "000000");
edit(0x52ca20, "af0547", "000000");
edit(0x52ca64, "b50447", "000000");
edit(0x52ca68, "810947", "000000");
edit(0x52ca6c, "f80947", "000000");
edit(0x52ca74, "8ff846", "000000");
edit(0x52ca8c, "b00c47", "000000");
edit(0x52caa4, "9f0447", "000000");
edit(0x52cacc, "c5f646", "000000");
edit(0x52d3b0, "b4c947", "80c240");
edit(0x52de40, "519d49", "70c240");
edit(0x52df04, "079449", "60c240");
edit(0x52f3d8, "bf9f1a", "429a19");
edit(0x52f3dc, "c364aa3b", "acc52737");
edit(0x530574, "e8a542", "000000");
edit(0x53159c, "d5f546", "000000");
edit(0x5315a4, "c6f546", "000000");
edit(0x5315cc, "a4f646", "000000");
edit(0x5315d4, "95f646", "000000");
edit(0x5315fc, "780447", "000000");
edit(0x531624, "7b0c47", "000000");
edit(0x53368d, "d04f", "0000");
edit(0x533694, "0bc94f", "000000");
edit(0x53369c, "eecf4f", "000000");
edit(0x5336a4, "73ca4f", "000000");
edit(0x5336ac, "dccf4f", "000000");
edit(0x5336d4, "0ad14f", "000000");
edit(0x5336dc, "fbd04f", "000000");
edit(0x5336e4, "ecd04f", "000000");
edit(0x53370c, "311050", "000000");
edit(0x533714, "241050", "000000");
edit(0x53373c, "a41050", "000000");
edit(0x533764, "5b2250", "000000");
edit(0x53c845, "72617068696373", "52415048494338");
edit(0x53c84d, "6c73", "4c53");
edit(0x53f6e4, "6772617068696373", "4752415048494338");
edit(0x53f6ed, "6c73", "4c53");
edit(0x54034b, "53", "38");
unfix(0x52ca00);
unfix(0x52ca20);
unfix(0x52ca64);
unfix(0x52ca68);
unfix(0x52ca6c);
unfix(0x52ca74);
unfix(0x52ca8c);
unfix(0x52caa4);
unfix(0x52cacc);
unfix(0x530574);
unfix(0x53159c);
unfix(0x5315a4);
unfix(0x5315cc);
unfix(0x5315d4);
unfix(0x5315fc);
unfix(0x531624);
unfix(0x53368c);
unfix(0x533694);
unfix(0x53369c);
unfix(0x5336a4);
unfix(0x5336ac);
unfix(0x5336d4);
unfix(0x5336dc);
unfix(0x5336e4);
unfix(0x53370c);
unfix(0x533714);
unfix(0x53373c);
unfix(0x533764);
fix(0x513d76);
fix(0x513e35);
fix(0x513fe1);
fix(0x500dc2);
fix(0x501057);
fix(0x502fb6);
fix(0x436067);
fix(0x436320);
fix(0x436487);
fix(0x4369a1);
fix(0x436aee);
fix(0x436b9d);
fix(0x436f31);
fix(0x437036);
fix(0x43713a);
fix(0x4371e9);
fix(0x4372c4);
fix(0x43749d);
fix(0x4376d0);
fix(0x43776b);
fix(0x4378a5);
fix(0x437c33);
fix(0x496952);
fix(0x4871bd);
fix(0x40d79c);
fix(0x4166dc);
fix(0x47d15a);
fix(0x49a8d4);
fix(0x415fae);
fix(0x4e690a);
fix(0x4e7c60);
fix(0x4e798a);
fix(0x4e7b9b);
fix(0x4e7e6f);
fix(0x4e7ee6);
fix(0x4e80a3);
fix(0x4ad44e);
fix(0x4ad514);
fix(0x462fb2);
fix(0x4e6b20);
fix(0x4e6c0b);
fix(0x4e6ce2);
fix(0x4e6e2b);
fix(0x4e708a);
fix(0x4e83e8);
fix(0x4e7f99);
fix(0x50e4ba);
fix(0x5012b3);
fix(0x506f92);
fix(0x502f7a);
fix(0x50270a);
fix(0x5027cd);
fix(0x502840);
fix(0x502946);
fix(0x5031b9);
fix(0x43f527);
fix(0x5038e2);
fix(0x503a67);
fix(0x505745);
fix(0x502428);
fix(0x50251e);
fix(0x5024f7);
fix(0x505ebe);
fix(0x50608f);
fix(0x5061a1);
fix(0x506318);
fix(0x5063b5);
fix(0x506699);
fix(0x5038f2);
fix(0x503902);
fix(0x503912);
fix(0x503922);
fix(0x503932);
fix(0x503942);

// Camera rotation and animated transforms share the original matrix operations.
redirect(0x51245a, "RotateCameraX");
redirect(0x5124d2, "RotateCameraY");
redirect(0x51366b, "ChannelTransform");
redirect(0x5138f1, "SpatialTransform");

// View callbacks and resume-slot operations.
redirect(0x407add, "StartSceneView");
redirect(0x407d73, "CancelSceneDrag");
redirect(0x414dd1, "ShowMusicError");
redirect(0x45f479, "ReleaseGameView");
redirect(0x491138, "RestoreResumeSlot");
redirect(0x491a41, "StoreResumeSlot");
redirect(0x49ba40, "RefreshSpeech");
redirect(0x4c7a2b, "FinishWindowPaint");
redirect(0x4cab88, "SetButtonImage");
redirect(0x4d398f, "ReadCursorPosition");
redirect(0x4d4eb4, "LimitCursor");
redirect(0x43ff49, "FinishInventoryDrag");

// View construction.
discardUnwind(0x530248, 0x41f722, 0x41f7b1);
redirect(0x41f722, "InitDialog1010");
discardUnwind(0x530298, 0x41fc51, 0x41fce0);
redirect(0x41fc51, "InitDialog1009");
discardUnwind(0x531a48, 0x47b7c0, 0x47b840);
redirect(0x47b7c0, "InitFixedDialog");
discardUnwind(0x532ac8, 0x4be000, 0x4be094);
redirect(0x4be000, "InitIndexedCanvas");
discardUnwind(0x532af0, 0x4be094, 0x4be12c);
redirect(0x4be094, "InitIndexedCanvasRows");
discardUnwind(0x531120, 0x45c766, 0x45c7ea);
redirect(0x45c766, "FinishMovieDialog");
discardUnwind(0x530bc0, 0x4460b0, 0x446130);
redirect(0x4460b0, "DeleteDialog");
discardUnwind(0x5302e8, 0x41ffe6, 0x4200b5);
redirect(0x41ffe6, "InitHelpView");
discardUnwind(0x5305f0, 0x42f160, 0x42f250);
redirect(0x42f160, "InitOptionsView");
discardUnwind(0x532238, 0x49bad0, 0x49bbbc);
redirect(0x49bad0, "InitFullView");
discardUnwind(0x5322b0, 0x49c7cb, 0x49c881);
redirect(0x49c7cb, "OpenFullView");
discardUnwind(0x532bb8, 0x4be510, 0x4be5ae);
redirect(0x4be510, "NewIndexedCanvas");
discardUnwind(0x52fba0, 0x402600, 0x40276d);
redirect(0x402600, "InitImageMenu");
discardUnwind(0x531ac0, 0x47c390, 0x47c4fe);
redirect(0x47c390, "InitProfileMenu");

// Puzzle resources.
discardUnwind(0x530720, 0x432dee, 0x432f35);
redirect(0x432dee, "LoadPanelCue");
discardUnwind(0x530a10, 0x441688, 0x4417cf);
redirect(0x441688, "LoadPatternCue");
discardUnwind(0x5320a8, 0x494962, 0x494aa9);
redirect(0x494962, "LoadTileCue");
discardUnwind(0x5306d0, 0x430be3, 0x430f6a);
redirect(0x430be3, "FinishScenePanel");
discardUnwind(0x5309c0, 0x440945, 0x440bb1);
redirect(0x440945, "FinishPatternScreen");
discardUnwind(0x532030, 0x492180, 0x4923f8);
redirect(0x492180, "FinishTileScreen");

// Session actions.
redirect(0x414cfd, "ShutdownScore");
redirect(0x42a8d8, "PumpPanel");
redirect(0x43c0f5, "CancelOverlay");
redirect(0x453d03, "DispatchScriptAction");
redirect(0x46285d, "FreeViewResources");
redirect(0x462eea, "ExitSession");
redirect(0x490800, "OpenGraphicsLibrary");

// The retired MMX registrar only published a kernel if the detector
// returned nonzero. The shipped detector always cleared that flag.
CHECK(game.read(0x55e508-base)==0 && game.read(0x52e338-base)==0x4ba6b7);
CHECK(relocs.count(0x52e338-base));
pointer(0x52e338, "Noop");
retire(0x55e94c, 0x55e98c);

// Retired scan templates and their alignment gap.

// Mesh edges.
redirect(0x510781, "OutsideEdgeList");
redirect(0x511029, "CrossingDistance");
redirect(0x511103, "IntersectDistance");

// Game heap.
redirect(0x42445e, "GameAllocate");
redirect(0x4247ff, "GameRelease");

// Only the top-level allocation and release APIs are called externally.

// Dialog actions.
redirect(0x4141b0, "RunPuzzleAction");
discardUnwind(0x530640, 0x42f2b8, 0x42f360);
redirect(0x42f2b8, "NamedOptions");
redirect(0x43a893, "TravelClick");
redirect(0x45b040, "ReportFileError");
discardUnwind(0x532be0, 0x4c0d51, 0x4c0e1f);
redirect(0x4c0d51, "WindowMessageDialog");
discardUnwind(0x530770, 0x439150, 0x439236);
redirect(0x439150, "InitBriefing");
redirect(0x47bec7, "ProfileClick");
redirect(0x47c0e6, "ChooseProfile");

// Puzzle playback.
redirect(0x495f79, "PlayTileCue");
redirect(0x434812, "PlayPanelCue");
redirect(0x44273c, "PlayPatternCue");
discardUnwind(0x530798, 0x439236, 0x439319);
redirect(0x439236, "CloseSharedImageDialog");
discardUnwind(0x5318e0, 0x479320, 0x4793f5);
redirect(0x479320, "CloseItemDialog");
discardUnwind(0x532388, 0x49ea0e, 0x49eacb);
redirect(0x49ea0e, "CloseLockedDecoder");

// Room panels.
redirect(0x41ddbe, "BeginRoomPan");
redirect(0x41df88, "EndRoomPan");
redirect(0x41e084, "MoveRoomPointer");
redirect(0x41e46a, "FocusMainPanel");
redirect(0x41e57f, "ResetRoomPanels");
redirect(0x412be1, "ReadBrainLevels");
redirect(0x471b2a, "NextAvailableChapter");

// Script panels.
redirect(0x4c7601, "FindWindowAtPoint");
redirect(0x4e0965, "ComboCommand");
redirect(0x453eca, "SkipDistanceOperands");
redirect(0x454269, "RunSceneScript");
redirect(0x455aa3, "CluePageCommand");
redirect(0x453bfa, "PlayScriptSound");
redirect(0x453f9a, "OpenScriptPanel");

// Selection dialogs.
discardUnwind(0x530cb0, 0x447edb, 0x448021);
redirect(0x447edb, "InitConfirmSelection");
discardUnwind(0x531480, 0x46d250, 0x46d360);
redirect(0x46d250, "InitSavedSelection");
discardUnwind(0x530d08, 0x4480c3, 0x4481cd);
redirect(0x4480c3, "ConfirmSelection");
redirect(0x4789e7, "SetupKeyGraphics");
discardUnwind(0x5311c8, 0x45eea0, 0x45ef95);
redirect(0x45eea0, "InitPassGraphic");
discardUnwind(0x531ba0, 0x47fa10, 0x47fb1d);
redirect(0x47fa10, "InitLabelWindow");

// Puzzle construction.
discardUnwind(0x5316d8, 0x473bf0, 0x473cee);
redirect(0x473bf0, "InitJigsawPanel");
discardUnwind(0x52ff68, 0x4168a0, 0x4169b1);
redirect(0x4168a0, "InitBrickPanel");
discardUnwind(0x5318b8, 0x4791b0, 0x479320);
redirect(0x4791b0, "InitLetterDial");
discardUnwind(0x530088, 0x41a130, 0x41a2ac);
redirect(0x41a130, "InitGearPanel");
discardUnwind(0x52fe90, 0x4155b0, 0x41574e);
redirect(0x4155b0, "InitKeypadPuzzle");
discardUnwind(0x5303c0, 0x422aa0, 0x422c35);
redirect(0x422aa0, "InitPhonePuzzle");
discardUnwind(0x530fb0, 0x456d00, 0x456e55);
redirect(0x456d00, "InitTextPuzzle");

// Board labels.
discardUnwind(0x530df0, 0x44bca0, 0x44be0e);
redirect(0x44bca0, "InitDominoPanel");
discardUnwind(0x5322d8, 0x49ca20, 0x49cb9d);
redirect(0x49ca20, "InitTemplePanel");
discardUnwind(0x5320d0, 0x497461, 0x4975f1);
redirect(0x497461, "InitPhrasePanel");
discardUnwind(0x5304b0, 0x427a52, 0x427bf5);
redirect(0x427a52, "InitTravelPanel");
discardUnwind(0x530f10, 0x454441, 0x454662);
redirect(0x454441, "InitCluePanel");

// Circuit panel.
discardUnwind(0x531f18, 0x48eff0, 0x48f229);
redirect(0x48eff0, "InitAlphabetPanel");
discardUnwind(0x531758, 0x474720, 0x4749ac);
redirect(0x474720, "InitCircuitPanel");
discardUnwind(0x531788, 0x4749ac, 0x474af8);
redirect(0x4749ac, "CloseCircuitPanel");
redirect(0x475245, "StartCircuitPanel");
redirect(0x4755b8, "RunCircuitPanel");
redirect(0x475c2f, "TickCircuitPanel");

// Archive reader.
discardUnwind(0x532350, 0x49e8e3, 0x49ea0e);
redirect(0x49e8e3, "InitArchiveReader");
redirect(0x49eacb, "OpenGameArchive");
redirect(0x50b411, "SetSceneTrackFlag");
redirect(0x49f8cf, "ReadArchiveMember");
redirect(0x4a05a7, "CloseAllArchives");

// Canvas raster.
redirect(0x48d1d0, "RunCanvasProgram");
redirect(0x4a3d76, "SelectCanvasRaster");
redirect(0x4a3fe0, "BindCanvasSource");
redirect(0x4a3c56, "ClearCanvasPixels");
redirect(0x4a4afe, "DrawPenPixel");
redirect(0x4a4c0e, "DrawCanvasPixel");

// Canvas storage.
redirect(0x4a1668, "CreateOwnedCanvas");
redirect(0x4a1b32, "CreateBufferCanvas");
redirect(0x4a1fbf, "CreateRowCanvas");
discardUnwind(0x532400, 0x4a23e9, 0x4a2eb6);
redirect(0x4a23e9, "WrapDisplayCanvas");
redirect(0x4a3a43, "DestroyPixelCanvas");

// Bitmap labels.
redirect(0x4b8f74, "DrawGlyph32");
redirect(0x4b9bd3, "DrawGlyph24");
redirect(0x4baa35, "DrawGlyph16");
redirect(0x4bb7f7, "DrawGlyph15");

// Canvas lines.
redirect(0x4a766d, "CopyBitmapText");
redirect(0x4a77dc, "CopyBitmapLabel");
redirect(0x4aebe7, "CanvasLineTo");

// Canvas copy.
redirect(0x4a7d7c, "BlitCanvas");
redirect(0x4a820e, "CopyCanvasRegion");
redirect(0x4a7a36, "ExtractCanvasRegion");
redirect(0x4a4cfa, "DrawCanvasRectangle");

// Control events.
redirect(0x4ea2b5, "MeasureStaticText");
redirect(0x49b667, "TickCaptionButton");
redirect(0x4d90ea, "ReleaseCheckbox");
discardUnwind(0x533060, 0x4d7800, 0x4d792a);
redirect(0x4d7800, "InitCheckbox");
redirect(0x491429, "ListProfiles");
redirect(0x419ae3, "SnapPanelPiece");
redirect(0x418600, "CheckBoardCode");

// Button input.
redirect(0x4cc26d, "ReleaseButton");
redirect(0x4cc456, "PressButton");
redirect(0x4cc6a9, "DoubleClickButton");
redirect(0x4cc8d4, "TrackButton");
redirect(0x4cd91b, "RepeatButton");
redirect(0x4d9232, "CheckboxKey");

// Saved profiles.
discardUnwind(0x5314d8, 0x46d402, 0x46d523);
redirect(0x46d402, "PickSavedProfile");
redirect(0x46d523, "RemoveSavedProfile");
redirect(0x46db4c, "SavedProfileEvent");
redirect(0x46c047, "ShowSavedDetails");

// Load profile.
redirect(0x46d877, "SetupSavedProfiles");
redirect(0x46de6b, "LoadSavedProfile");
redirect(0x46e156, "InspectSavedProfile");

// Save list.
redirect(0x491286, "EnumerateSavedGames");
redirect(0x46c309, "AppendSavedGame");
redirect(0x46c666, "PopulateSavedGames");

// Magnetic key.
redirect(0x46e548, "DrawMagneticPattern");
redirect(0x46e8c3, "OpenMagneticKey");
redirect(0x46eb86, "TickMagneticKey");

// Delete save.
redirect(0x46beac, "DeleteSelectedSave");

// Flic frames.
redirect(0x48c65d, "CopyFlicPixels");
redirect(0x48c779, "DecodeFlicFrame");
redirect(0x48c9f0, "DecodeFlicPalette");
redirect(0x48cb41, "NextFlicFrame");
redirect(0x48cdae, "NextFlicPalette");
redirect(0x48d005, "SeekFlicFrame");
redirect(0x48dab4, "LoadSequenceView");

// Flic storage.
discardUnwind(0x531dc0, 0x485b50, 0x486029);
redirect(0x485b50, "OpenFlicFile");
discardUnwind(0x531df0, 0x486029, 0x486633);
redirect(0x486029, "OpenFlicMember");
discardUnwind(0x531e20, 0x486633, 0x486a80);
redirect(0x486633, "OpenFlicMemory");
redirect(0x486a80, "CloseFlic");

// Canvas overlay.
discardUnwind(0x532e00, 0x4c810d, 0x4c8202);
redirect(0x4c810d, "CaptureTgaScreen");
redirect(0x48235a, "ClearPanelOverlay");
redirect(0x444c5d, "RestoreCanvasArea");

// Action icons.
redirect(0x48213f, "CloseActionIcons");
discardUnwind(0x531c90, 0x48247b, 0x482782);
redirect(0x48247b, "TickActionIcons");
redirect(0x48287a, "PaintActionIcons");

// Action grid.
discardUnwind(0x531c18, 0x48054e, 0x480705);
redirect(0x48054e, "InitActionGrid");
discardUnwind(0x531c68, 0x481e3e, 0x48213f);
redirect(0x481e3e, "OpenActionGrid");
discardUnwind(0x531bf0, 0x480290, 0x480522);
redirect(0x480290, "SelectRoomAction");

// Strip buttons.
discardUnwind(0x531ce8, 0x483b8f, 0x483e05);
redirect(0x483b8f, "InitStripButton");
redirect(0x483f7e, "DrawStripButton");
redirect(0x4840ba, "ShowStripButton");
redirect(0x484432, "RenderStripButton");

// Scene progress.
redirect(0x484f0f, "TrimPlayerName");
discardUnwind(0x531d70, 0x4850c4, 0x485272);
redirect(0x4850c4, "InitSceneProgress");
redirect(0x485392, "ShowSceneProgress");
redirect(0x485636, "AdvanceSceneGauge");

// New player.
discardUnwind(0x531a98, 0x47b8a8, 0x47ba28);
redirect(0x47b8a8, "StartPlayerProfile");
redirect(0x47ba28, "DeletePlayerProfile");
redirect(0x47bd28, "SetupPlayerList");

// Puzzle keypads.
redirect(0x47a80a, "PressPinKey");
redirect(0x479ca9, "PressLetterKey");
redirect(0x47aab8, "ClickPinKey");

// Navigation panel.
redirect(0x478b37, "ChooseCodeDigit");
redirect(0x47e505, "BeginNavigationDrag");
redirect(0x47e046, "HoverNavigation");
discardUnwind(0x531b38, 0x47d42a, 0x47d75f);
redirect(0x47d42a, "InitNavigationPanel");
redirect(0x47d85c, "PositionNavigationPanel");
redirect(0x47da2b, "ClickNavigationPanel");

// Video chapters.
discardUnwind(0x531628, 0x470cf0, 0x470ef9);
redirect(0x470cf0, "InitVideoPuzzle");
discardUnwind(0x531650, 0x470ef9, 0x471015);
redirect(0x470ef9, "CloseVideoPuzzle");
redirect(0x471765, "ChooseVideoChapter");
redirect(0x47195d, "ListVideoChapters");

// Choice panel.
redirect(0x477c9d, "PlaceChoicePanel");
redirect(0x477e1f, "ClickChoicePanel");
redirect(0x473a72, "RenderOverlaySprite");

// Choice notes.
discardUnwind(0x531818, 0x476c05, 0x476dc8);
redirect(0x476c05, "CloseChoicePanel");
redirect(0x476f41, "LoadChoiceNotes");
redirect(0x47c849, "PreferencesDialogKey");

// Choice animation.
discardUnwind(0x5317d8, 0x476850, 0x476c05);
redirect(0x476850, "InitChoicePanel");
redirect(0x477726, "OpenChoicePanel");

// Binding events.
redirect(0x459c3c, "BindingDialogKey");
redirect(0x459d51, "BindingCommand");
redirect(0x459e72, "ChangeBinding");
redirect(0x45a571, "ResetBindings");

// Binding layout.
discardUnwind(0x531028, 0x4594e0, 0x459697);
redirect(0x4594e0, "InitBindingDialog");
redirect(0x45999b, "PopulateBindings");
redirect(0x459fe3, "PickBinding");

// Dialog focus.
redirect(0x402939, "ImageMenuKey");
redirect(0x40c91b, "SliderMenuKey");
redirect(0x4418a3, "SequenceDialogKey");
redirect(0x499c0a, "SoundMenuKey");

// Sound dialog.
discardUnwind(0x532178, 0x499246, 0x499407);
redirect(0x499246, "CloseSoundDialog");
discardUnwind(0x5321a0, 0x499407, 0x499b7d);
redirect(0x499407, "CreateSoundControls");
redirect(0x499d51, "SoundControlCommand");
redirect(0x49a182, "PaintSoundDialog");
redirect(0x49a616, "ResetSoundControls");

// Score startup.
redirect(0x414ac0, "InitializeScore");

// Room score.
redirect(0x414e73, "LoadRoomScore");
redirect(0x4147f1, "SelectDirectoryEntry");

// Sequence input.
redirect(0x4159c8, "ClickSequenceKey");
redirect(0x415bb1, "KeepSequencePrefix");
discardUnwind(0x52ff10, 0x415d50, 0x415f11);
redirect(0x415d50, "InitConfigurationDialog");

// Brain events.
redirect(0x4113a7, "PaintBrainIndicator");
redirect(0x4114a6, "PaintBrainMeter");
redirect(0x41384d, "AddBrainActor");
redirect(0x4139ed, "BrainPointer");
redirect(0x413b1e, "BrainTimer");

// Brain board.
redirect(0x4125fc, "StartBrainPuzzle");
redirect(0x412f5e, "AdvanceBrainActor");

// Pattern layout.
redirect(0x4410fa, "LabelPatternButton");
redirect(0x441351, "StartPatternDialog");
discardUnwind(0x5309e8, 0x4414d0, 0x441688);
redirect(0x4414d0, "ReadPatternFrames");

// Pattern labels.
redirect(0x440d3b, "DrawPatternLabel");
redirect(0x440ecf, "DrawSmoothPatternLabel");
redirect(0x4419e8, "PatternShortcut");
redirect(0x441fd9, "RestorePatternDialog");

// Panel commands.
redirect(0x40895c, "PanelNewGame");
redirect(0x408abe, "PanelLoadGame");
redirect(0x408cb7, "PanelSaveGame");
redirect(0x408df3, "PanelConfigure");
redirect(0x40900e, "PanelQuit");

// Panel movies.
redirect(0x407b66, "ChoosePanelCommand");
redirect(0x407fa5, "PlayPanelOpening");
redirect(0x408291, "PlayPanelClosing");

// Folding pane.
redirect(0x405fe8, "FoldPane");
redirect(0x4070c3, "StartPanePreview");
redirect(0x407210, "StopPanePreview");
redirect(0x40857d, "HoverCommandPane");

// Side hover.
redirect(0x43b4e4, "HoverTravelPane");
redirect(0x43da71, "HoverInventoryPane");

// Dock layout.
discardUnwind(0x52fbf0, 0x403f80, 0x404260);
redirect(0x403f80, "InitDockPane");
redirect(0x404306, "LayoutDockPane");
redirect(0x406260, "SetPaneDocking");

// Clue display.
redirect(0x40de9d, "RefreshClues");
redirect(0x40dfa5, "DrawClueScore");
redirect(0x40e994, "ListClues");

// Slide open.
redirect(0x404975, "SlidePaneOpen");

// Dock paint.
redirect(0x406656, "RepaintDockPane");

// Top panel.
discardUnwind(0x52fc40, 0x407600, 0x407a07);
redirect(0x407600, "InitTopPanel");

// Travel view.
redirect(0x4275e2, "RefreshTravelView");
redirect(0x4277f7, "CheckTravelMedia");
redirect(0x42812c, "MarkTravelTab");

// Help resources.
redirect(0x4d98e8, "LookupGameString");
discardUnwind(0x532d98, 0x4c59e7, 0x4c5b11);
redirect(0x4c59e7, "OpenDialogHelp");
discardUnwind(0x530370, 0x420768, 0x42088d);
redirect(0x420768, "InitHelpList");

// History view.
redirect(0x41fce0, "FillHelpHistory");
redirect(0x41feb7, "HandleHelpHistory");
redirect(0x42efa0, "CaptureSceneBackdrop");

// Canvas clipping.
redirect(0x4906c9, "ClearCaptionCanvas");
redirect(0x4d4fc9, "ApplyCursorClip");

// Script captions.
discardUnwind(0x530e90, 0x451029, 0x45122f);
redirect(0x451029, "InitCaptionList");
redirect(0x4512cd, "AppendScriptCaption");
discardUnwind(0x530ee8, 0x451423, 0x4515fb);
redirect(0x451423, "PlayScriptCaptions");

// Media lookups.
redirect(0x443137, "LookupMovieFooter");
redirect(0x45ba54, "ResolveMovieVolume");
discardUnwind(0x531078, 0x45b545, 0x45b93f);
redirect(0x45ac82, "LocalExaminationPath");
redirect(0x45bb54, "LocalDataPath");

// Board selections.
redirect(0x49814a, "SelectGridLetter");
redirect(0x434700, "PickUpBoardTile");
redirect(0x49cfb1, "MatchGridTarget");
redirect(0x4672da, "ReleaseLargeSlots");

// Camera motion.
redirect(0x50d705, "PitchCamera");
redirect(0x50e5a7, "PrepareProjection");
redirect(0x51050a, "LimitCornerMotion");
redirect(0x51661a, "NormalizeCameraBasis");

// Camera planes.
redirect(0x50d586, "YawCamera");
redirect(0x50da37, "SetProjectionPlanes");
redirect(0x50dc11, "UpdateFrustum");

// Project and slide.
redirect(0x510606, "SolveWallContact");

// Sweep motion.
redirect(0x5102e0, "NextCollisionEdge");
redirect(0x51086f, "SweepMotion");

// Height path.
redirect(0x5111e6, "TrackFloorHeight");
redirect(0x5113d7, "MoveAcrossSteps");

// Visible faces.
redirect(0x514957, "VisitVisibleFaces");

// Polygon clipping.
discardUnwind(0x533928, 0x50dd6a, 0x50e09a);
redirect(0x50dd6a, "InitViewVolume");
redirect(0x50ea22, "ClipViewPolygon");

// Horizontal scroll.
discardUnwind(0x533418, 0x4ea440, 0x4ea5b1);
redirect(0x4ea440, "InitHorizontalScroll");
redirect(0x4eb19f, "PressHorizontalScroll");
redirect(0x4eb3bd, "ReleaseHorizontalScroll");

// Windows dispatches input and window timers directly.
redirect(0x4c6de6, "DispatchFilteredInput");
redirect(0x4edb69, "CancelWindowClock");

// Scroll paint.
redirect(0x4eb694, "PaintHorizontalScroll");
redirect(0x4ec9e1, "RepeatHorizontalScroll");
discardUnwind(0x533468, 0x4ecd4e, 0x4ecf55);
redirect(0x4ecd4e, "LoadHorizontalThumb");

// Message dialog.
discardUnwind(0x532c38, 0x4c1fb0, 0x4c21e5);
redirect(0x4c1fb0, "InitGameDialog");
discardUnwind(0x533350, 0x4e6060, 0x4e61f8);
redirect(0x4e6060, "InitGameMessage");
redirect(0x4e62fb, "LayoutGameMessage");

// List control.
discardUnwind(0x5332f8, 0x4e25b0, 0x4e28da);
redirect(0x4e25b0, "InitListControl");
redirect(0x4e434b, "ReleaseListControl");
redirect(0x4e551d, "ResetListControl");
redirect(0x4e5b77, "ScrollListTimer");

// List rows.
redirect(0x4e4a26, "AddListRow");

// List input.
redirect(0x4e3c4d, "DragListSelection");
redirect(0x4e3f5f, "PressListControl");

// List paint.
redirect(0x4e2dee, "PaintListRow");
redirect(0x4e34fe, "UpdateListRows");

// Vertical scroll.
discardUnwind(0x5331d0, 0x4dc110, 0x4dc34f);
redirect(0x4dc110, "InitVerticalScroll");
redirect(0x4dc789, "HitVerticalScroll");
redirect(0x4dcac6, "DragVerticalScroll");
redirect(0x4dd094, "PressVerticalScroll");
redirect(0x4dd242, "ReleaseVerticalScroll");
redirect(0x4def32, "RepeatVerticalScroll");

// Vertical art.
redirect(0x4dd9ad, "PaintVerticalTrack");
redirect(0x4de4ec, "PaintDownArrow");
discardUnwind(0x533220, 0x4df253, 0x4df464);
redirect(0x4df253, "LoadVerticalThumb");

// Picture files.
discardUnwind(0x533138, 0x4daa7b, 0x4dac7b);
redirect(0x4daa7b, "InitFilePicture");
discardUnwind(0x533160, 0x4dac7b, 0x4dae81);
redirect(0x4dac7b, "InitArchivePicture");
redirect(0x4db1ad, "ReadTgaFile");
discardUnwind(0x533188, 0x4db52e, 0x4db903);
redirect(0x4db52e, "CreatePictureCanvas");
redirect(0x4db903, "BuildTgaCanvas");
redirect(0x4dbc46, "SaveTgaFile");
redirect(0x4dbfec, "BuildGifCanvas");

// Font cache.
redirect(0x4d96e9, "CloseResourceCache");
discardUnwind(0x5330b0, 0x4d9af6, 0x4d9f95);
redirect(0x4d9af6, "FindBitmapFont");
discardUnwind(0x5330e8, 0x4d9f95, 0x4da235);
redirect(0x4d9f95, "FindSmoothFont");
discardUnwind(0x533110, 0x4da235, 0x4da4b2);
redirect(0x4da235, "ReadSmoothFont");

// Radio input.
discardUnwind(0x533010, 0x4d5fd0, 0x4d6134);
redirect(0x4d5fd0, "InitRadio");
redirect(0x4d730b, "ReleaseRadio");
redirect(0x4d757f, "RadioKey");

// Checkbox paint.
redirect(0x4d7a36, "PaintCheckbox");

// Canvas gradient.
redirect(0x4a5dba, "FillCanvasGradient");

// Dropdown.
discardUnwind(0x533248, 0x4df860, 0x4dfd20);
redirect(0x4df860, "InitDropdown");
redirect(0x4dfdc9, "PaintDropdown");
redirect(0x4dffc7, "PaintDropdownButton");
discardUnwind(0x5332d0, 0x4e1f9f, 0x4e22dc);
redirect(0x4e1f9f, "InitPictureStrip");

// Label paint.
redirect(0x4e9b89, "PaintStaticLabel");
redirect(0x4ed07c, "PaintGroupFrame");

// Pointer view.
redirect(0x4ac963, "CloneCanvasView");
discardUnwind(0x532f80, 0x4d0330, 0x4d04dc);
redirect(0x4d0330, "InitPointerView");
discardUnwind(0x532fa8, 0x4d04dc, 0x4d0656);
redirect(0x4d04dc, "ClosePointerView");
discardUnwind(0x532fd0, 0x4d0656, 0x4d0ab6);
redirect(0x4d0656, "SelectPointerStyle");
redirect(0x4d5dc0, "DrawPointerFrame");

// Pointer hide.
redirect(0x4d2039, "UseSystemPointer");
redirect(0x4d4373, "HidePointerView");

// Dialog loop.
discardUnwind(0x532cb0, 0x4c33d8, 0x4c36a4);
redirect(0x4c33d8, "RunModalDialog");
discardUnwind(0x532cd8, 0x4c36a4, 0x4c3954);
redirect(0x4c36a4, "RunModelessDialog");
redirect(0x4c4a59, "MoveDialogOutline");
redirect(0x4c4cd4, "BeginDialogDrag");

// Window service.
discardUnwind(0x532dc0, 0x4c6170, 0x4c6b8a);
redirect(0x4c6170, "InitWindowService");
redirect(0x4c6b8a, "CloseWindowService");
redirect(0x4c76b4, "BeginWindowPaint");
redirect(0x4c7a71, "StartWindowPaint");

// Entry control.
discardUnwind(0x532f30, 0x4ce280, 0x4ce484);
redirect(0x4ce280, "CreateEntryField");
redirect(0x4ce5e1, "PaintEntryField");
redirect(0x4cef67, "DragEntrySelection");
redirect(0x4cf0f9, "InsertEntryCharacter");
redirect(0x4cf367, "HandleEntryKey");
redirect(0x4cfe46, "DrawEntryCaret");

// Button artwork.
discardUnwind(0x532f08, 0x4cdae3, 0x4cdc6e);
redirect(0x4cdae3, "LoadButtonArtwork");
redirect(0x4cdc6e, "PrintButtonCaption");

// Button animation.
redirect(0x4cae03, "DrawPressButton");
redirect(0x4caf8d, "AnimateButtonFrames");

// Panel artwork.
discardUnwind(0x532c08, 0x4c1ace, 0x4c1e8a);
redirect(0x4c1ace, "ReadPanelArtwork");
discardUnwind(0x530d30, 0x448b10, 0x448ec4);
redirect(0x448b10, "LoadGifArtwork");
redirect(0x4a92cd, "StretchCanvasRegion");

// Dialog resources.
discardUnwind(0x532c88, 0x4c2d8a, 0x4c33d8);
redirect(0x4c2d8a, "CreateFormWindow");
discardUnwind(0x532d00, 0x4c3954, 0x4c4845);
redirect(0x4c3954, "CreateDialogControl");
redirect(0x4c5c26, "ParseControlTitle");
discardUnwind(0x532e28, 0x4c8660, 0x4c8915);
redirect(0x4c8660, "InitDialogButton");

redirect(0x4c4f70, "DismissDialogOutline");

redirect(0x4ccf59, "ShowButtonTip");
redirect(0x4cd515, "HideButtonTip");

redirect(0x4b5989, "DrawAntialiasedText");
redirect(0x4c23ed, "PaintDialogPanel");

discardUnwind(0x532eb8, 0x4ca042, 0x4cab88);
redirect(0x4ca042, "BuildPressedArtwork");
redirect(0x4cb2a0, "PaintStandardButton");

redirect(0x46cacc, "PaintSaveColumns");
redirect(0x42098f, "PaintHelpRow");
redirect(0x44a44e, "PaintDocumentPreview");
redirect(0x41acd3, "InitializeGearPanel");

discardUnwind(0x5308b8, 0x43c8d0, 0x43d1dc);
redirect(0x43c8d0, "InitInventoryPane");
redirect(0x468733, "AnimateInventorySlot");

discardUnwind(0x530a60, 0x443980, 0x443fa0);
redirect(0x443980, "InitConfigurationMenu");
discardUnwind(0x530dc0, 0x4492e7, 0x449a37);
redirect(0x4492e7, "BeginItemExamination");

// The private file browser lost its only factories at 444d60 and 444e32.
// Its dialog table, initializer, command handler and scanner form a closed set.
retire(0x52ba98, 0x52bb78);

redirect(0x4c55d6, "PaintDialogInterior");
redirect(0x4c128f, "RepaintWindowArea");
redirect(0x4bf0c2, "HideGameWindow");
redirect(0x4bee5b, "CloseGameWindow");
redirect(0x4bf3ea, "GameWindowCharacter");
redirect(0x4cc0bf, "DrawButtonFocus");
discardUnwind(0x532ee0, 0x4cabb8, 0x4cae03);
redirect(0x4cabb8, "LoadPictureFrame");
redirect(0x4313a0, "PaintPuzzlePiece");

redirect(0x4679e3, "PaintInventorySlot");
redirect(0x46841b, "RefreshInventorySlots");
redirect(0x43ef59, "RestoreInventorySlider");
redirect(0x43f61d, "PaintInventoryHeader");
discardUnwind(0x530938, 0x43f34f, 0x43f525);
redirect(0x43f34f, "InventoryHintTimer");
redirect(0x449f3a, "PaintExaminationMatte");
redirect(0x42ea1e, "PaintResponsePanel");
redirect(0x42ecd8, "SelectResponseRow");

redirect(0x492f03, "PaintPuzzleScore");
redirect(0x49324b, "PaintPuzzleMeter");
redirect(0x493efe, "PaintPuzzleCaption");
redirect(0x4940ca, "ShowPuzzleNotice");
redirect(0x496049, "PaintPuzzleLabels");

redirect(0x4236e9, "PaintOwnerCaption");
redirect(0x456a90, "PaintNameLabel");
redirect(0x471d5c, "PaintFramedListRow");
redirect(0x48ede6, "PaintAlphabetRow");
redirect(0x49c025, "PaintListEvent");

redirect(0x4311c6, "MoveBoardPiece");
redirect(0x434f3e, "TurnBoardPiece");
redirect(0x435187, "OrientBoardPiece");
redirect(0x433f5e, "PaintPieceBoard");
redirect(0x434ad0, "RefreshBoardPiece");

redirect(0x475dab, "PickUpLayeredTile");

redirect(0x4564e5, "NamePanelTimer");

redirect(0x40b0a8, "LoadTurnLabels");
redirect(0x40bc52, "ReplayBoardMove");
redirect(0x417365, "DropDomino");
redirect(0x417944, "CheckDominoRow");
redirect(0x419239, "EditWordPanel");
redirect(0x419bee, "SnapMagneticPiece");
redirect(0x422f89, "UpdateGreenPrompt");
redirect(0x433a18, "PressPieceBoard");
redirect(0x49267d, "SweepRailTargets");
redirect(0x492c40, "SpawnRailTarget");
redirect(0x496384, "FireRailShot");
redirect(0x4989f0, "LetterGridKey");

redirect(0x41da15, "PanFromPointer");
redirect(0x41dc7c, "DropSceneItem");
redirect(0x41e239, "SceneHotKey");
redirect(0x41f580, "FormatProfileDialog");
redirect(0x43aedc, "RunJournalPanel");
redirect(0x43bec0, "ResetJournalScroll");
redirect(0x43d832, "ResetInventoryPages");
redirect(0x43ea9b, "PickInventoryEntry");
redirect(0x46295c, "RunSceneEvents");

redirect(0x41f819, "InitHelpSearch");
redirect(0x41fa32, "HelpSearchAction");
redirect(0x421496, "LoadHelpRecord");
redirect(0x420580, "SelectHelpRecord");
discardUnwind(0x530398, 0x4212c0, 0x421496);
redirect(0x4212c0, "ShowHelpRecord");
redirect(0x42f360, "InitTextOptions");
discardUnwind(0x530890, 0x43c180, 0x43c35b);
redirect(0x43c180, "JournalHintTimer");
discardUnwind(0x532288, 0x49bc7b, 0x49be56);
redirect(0x49bc7b, "InitNoteEntry");
redirect(0x49be6c, "NoteEntryAction");

discardUnwind(0x530488, 0x4270b2, 0x4271de);
redirect(0x4270b2, "CacheTravelThumbnail");
discardUnwind(0x5313b8, 0x468058, 0x468184);
redirect(0x468058, "CacheItemThumbnail");
discardUnwind(0x530968, 0x43fa36, 0x43fc0d);
redirect(0x43fa36, "SetCarriedItem");
redirect(0x447d40, "FormatItemTitle");
discardUnwind(0x530d60, 0x448ec4, 0x4490c9);
redirect(0x448ec4, "InitExaminationDialog");
discardUnwind(0x530d90, 0x4490c9, 0x449256);
redirect(0x4490c9, "DestroyExaminationDialog");
redirect(0x449cd7, "CloseExaminationDialog");

redirect(0x490fcd, "RemovePlayerFiles");
redirect(0x491a9a, "WriteSaveSlot");
redirect(0x44885b, "ConfirmSaveSlot");

redirect(0x42826d, "DrawSelectorChoice");
redirect(0x428448, "InitSelectorPanel");
redirect(0x4285fd, "SubmitSelector");
redirect(0x4287af, "HoverSelector");
redirect(0x4579bb, "RefreshFiveEntries");
redirect(0x457f10, "PickFiveEntry");
redirect(0x45c37f, "LayoutMediaPrompt");

redirect(0x418a9a, "DrawWordBlanks");
redirect(0x41a931, "PaintWheelTiles");
redirect(0x41aacf, "PaintTileFrame");
redirect(0x42683b, "RefreshTravelNumber");
redirect(0x454fe6, "FinishJigsawPanel");
redirect(0x48fb53, "RefreshTypedLetters");
redirect(0x49cd89, "MarkGridTarget");

discardUnwind(0x52fca8, 0x409502, 0x409869);
redirect(0x409502, "InitChessBoard");
redirect(0x409d29, "DrawTurnMessage");
redirect(0x40b232, "PlayChessMove");
redirect(0x40b69e, "PickChessMove");
redirect(0x40b961, "CommitChessTurn");

redirect(0x416aae, "ScanDominoBoard");
redirect(0x417a97, "CheckDominoShape");
discardUnwind(0x52ffe0, 0x417f80, 0x4183e4);
redirect(0x417f80, "InitWordBoard");
redirect(0x418773, "PaintChangedLetters");
discardUnwind(0x530060, 0x418bea, 0x418e07);
redirect(0x418bea, "StartWordBoard");
redirect(0x418e07, "RemoveWordTile");
redirect(0x41943e, "PressWordBoard");
redirect(0x4196e6, "DropMagnet");

discardUnwind(0x52fd20, 0x40bed0, 0x40c130);
redirect(0x40bed0, "ConfigIconSetup");
redirect(0x40f2d9, "PaintWrappedPanel");
discardUnwind(0x52fe18, 0x40ff20, 0x410497);
redirect(0x40ff20, "SlotPanelSetup");
redirect(0x41a314, "RotateWheels");
redirect(0x41b2e3, "ClickWheelLever");

redirect(0x41d612, "PollMotionWindow");
discardUnwind(0x530338, 0x420181, 0x420580);
redirect(0x420181, "PageWindowClick");
redirect(0x425e31, "FillTravelPanel");
redirect(0x426a87, "TravelToPlace");

redirect(0x426d41, "SetupCaptionPair");
redirect(0x42736c, "UpdateTravelFlags");
redirect(0x43188d, "CenterPuzzleButton");
redirect(0x433693, "PuzzleShortcut");
redirect(0x439789, "DigitLockMessage");

discardUnwind(0x5307e8, 0x439c08, 0x439eb5);
redirect(0x439c08, "PlayPairedClips");
redirect(0x43b167, "ClickTravelJournal");
redirect(0x43d3a4, "ClickInventoryList");
redirect(0x43e30a, "PressInventoryBag");

redirect(0x43ec23, "InventoryScrollBounds");
redirect(0x43f103, "RecomputeInventoryScroll");
redirect(0x44492b, "DrawDigitPanel");
redirect(0x4481cd, "InitializeSaveStamp");
redirect(0x44af6f, "StartExaminationVoice");

redirect(0x44f046, "BuyScriptPoints");
redirect(0x4509f8, "ShowScoreSummary");
redirect(0x4535a4, "ReadLegacyDistanceCue");
redirect(0x455192, "InitializePageControls");
redirect(0x455375, "WrapDocumentPages");
redirect(0x457d03, "ChangeWordEntry");

discardUnwind(0x531240, 0x45f130, 0x45f455);
redirect(0x45f130, "CreateDisplayCanvas");
discardUnwind(0x531368, 0x46238b, 0x46285d);
redirect(0x46238b, "InitializeGameTheme");
discardUnwind(0x531390, 0x466ff0, 0x4672da);
redirect(0x466ff0, "InitializeIconBag");
redirect(0x46b29a, "SelectGameChapter");
redirect(0x46b5c4, "LoadGameChapter");

discardUnwind(0x5316a0, 0x472ab4, 0x472fa6);
redirect(0x472ab4, "LoadPuzzleAnimation");
redirect(0x472fa6, "SaveAnimationBackground");
redirect(0x4741f8, "DragPuzzlePath");
discardUnwind(0x531a20, 0x47b475, 0x47b6dd);
redirect(0x47b475, "ShowSolvedArtwork");
redirect(0x47f697, "NavigationTap");
redirect(0x47fbab, "DrawStatusBadge");

redirect(0x48d692, "SettleBoardPiece");
redirect(0x48dbbd, "ReadMovieSequence");
redirect(0x48f3f4, "LetterPanelKey");
redirect(0x48f6a2, "PasswordPanelMessage");
redirect(0x490cad, "CheckQueenBoard");
redirect(0x49154c, "RestoreSavedProfile");

discardUnwind(0x532008, 0x491d40, 0x492180);
redirect(0x491d40, "InitializeActorPanel");
redirect(0x492489, "TickGridActor");
redirect(0x493b27, "HighlightGridDots");
redirect(0x493d3e, "RestoreGridDots");
discardUnwind(0x532080, 0x494611, 0x4948df);
redirect(0x494611, "StartActorGrid");
redirect(0x494d16, "AcquireGridActor");
redirect(0x495073, "ActorGridKey");
redirect(0x4961c2, "SetGridActorPose");

discardUnwind(0x532148, 0x498f40, 0x499246);
redirect(0x498f40, "InitializeConfigGallery");
redirect(0x4b7d0c, "DefaultIndexedPalette");
redirect(0x4b7fdd, "LoadDevicePalette");
redirect(0x4ba732, "BuildImagePalette");

// Menu callbacks retain their addresses for game vtables and direct calls.
discardUnwind(0x52fd78, 0x40c22d, 0x40c91b);
redirect(0x40c22d, "AdvancedInit");
redirect(0x40c260, "AudioInit");
redirect(0x40c270, "AudioCommand");
redirect(0x40c280, "BasicCommand");
redirect(0x40c290, "VideoCommand");
redirect(0x40c2a0, "LoadOptions");
redirect(0x40c2b0, "SoundLevel");
redirect(0x40c2c0, "MusicLevel");
redirect(0x40c2d0, "SpriteEdge");
redirect(0x40c2e0, "SpriteScan");
redirect(0x40c2f0, "NotebookStill");
redirect(0x40ca86, "AdvancedCommand");
redirect(0x47c566, "BasicInit");
redirect(0x47ce51, "BasicDefaults");

// Display size and texture budget keep their original callback addresses.
redirect(0x469796, "ViewSize");
redirect(0x5066f8, "Budget");
discardUnwind(0x531ec8, 0x48ded2, 0x48e66e);

redirect(0x4f952b, "ViewTrackPlay");
redirect(0x4f9559, "ViewTrackSetFrame");
redirect(0x4f95ce, "ViewTrackFinished");
redirect(0x4f962d, "ViewTrackStop");
redirect(0x4f9657, "ViewTrackCount");
redirect(0x4f9681, "ViewTrackFrame");
redirect(0x4f96ab, "ViewTrackDuration");
redirect(0x4f96d9, "ViewTrackOrigin");
redirect(0x4f9812, "SequenceFrame");
redirect(0x4f987a, "SequenceFinished");
redirect(0x50ade9, "SceneTrackPlay");
redirect(0x50ae43, "SceneTrackPlaying");
redirect(0x50b1ae, "SceneTrackStop");
redirect(0x50b204, "SceneTrackCount");
redirect(0x50b25f, "SceneTrackFrame");
redirect(0x50b2ba, "SceneTrackSetFrame");
redirect(0x50b314, "SceneTrackDuration");
redirect(0x50b36e, "SceneTrackOrigin");

redirect(0x4f9212, "ViewForwardEvent");
redirect(0x4f924d, "SceneItemAt");
redirect(0x4f9707, "TickSceneSequences");
redirect(0x4f9906, "StartSceneSequence");
redirect(0x4f9a7a, "SetSequenceMode");
redirect(0x4f9b0d, "PauseSceneSequence");
redirect(0x4f9b74, "ResumeSceneSequence");
redirect(0x4f9bf5, "RestartSceneSequence");
redirect(0x4f9cac, "SetViewTrackFlag");
redirect(0x4f9d76, "SetViewMotionFlag");

redirect(0x4f4910, "SetSceneScale");
redirect(0x4f4972, "SetStandingHeight");
redirect(0x4f80a3, "CheckViewDisplay");
redirect(0x4f8114, "StopViewMotion");
redirect(0x4f8378, "CenterPitch");
redirect(0x4f83e9, "CenterHeight");
redirect(0x4f845d, "SetWalkPreset");
redirect(0x4f84e3, "MoveForward");
redirect(0x4f8510, "MoveSideways");
redirect(0x4f853d, "PitchView");
redirect(0x4f8592, "TurnView");
redirect(0x4f85da, "ChangeHeight");
redirect(0x5066c1, "ViewModeAvailable");
redirect(0x509cbf, "SelectSceneSlot");
redirect(0x50d0ad, "SetSceneMotionFlag");
discardUnwind(0x5310f0, 0x45c60d, 0x45c766);

redirect(0x4254f1, "TravelVolumeMask");
redirect(0x446222, "CopySceneSettings");
redirect(0x45c590, "SetupSharedClip");
redirect(0x45c5aa, "InitSharedClip");
redirect(0x45c60d, "InitMovieDialog");
redirect(0x45c7ea, "RunDialogClip");
redirect(0x45d74a, "EndDialogClip");
redirect(0x45e912, "MovieSystemKey");
redirect(0x45ea75, "CloseSceneMovie");
redirect(0x4bf31f, "HasWindowAncestor");
redirect(0x4cf967, "UpdateMatchedControl");
redirect(0x4e57cb, "VisibleListRow");
redirect(0x4e67a0, "InitCanvasState");
redirect(0x4e68ea, "FinishCanvasState");
redirect(0x4f5804, "ReleaseViewDisplay");

redirect(0x43027f, "CheckTravelUnlock");
redirect(0x432f84, "LoadPanelRange");
redirect(0x444094, "ShowConfiguration");
redirect(0x449256, "ShowItemDetails");
redirect(0x4782cf, "PanelFunctionKey");
redirect(0x4b95d0, "SetSurfaceColor");

redirect(0x45637b, "NamePress");
redirect(0x456418, "NameRelease");
redirect(0x47af43, "PageRelease");
redirect(0x47afd8, "PageHover");
redirect(0x48fa98, "ListPageHover");
redirect(0x498b9a, "GalleryPress");
redirect(0x498cc1, "GalleryHover");
redirect(0x4e4e3b, "ReplaceRowLabel");
redirect(0x4f40f2, "FreeSceneStorage");
redirect(0x4f4287, "SceneObjectPoint");
redirect(0x4f431d, "ClearSceneBit");
redirect(0x4f43af, "SetSceneBit");
redirect(0x4f9361, "SceneVariant");
redirect(0x4f942d, "RestoreViewCanvas");

redirect(0x40faa4, "CaptionFitsPanel");
redirect(0x415239, "SuspendRoomScore");
redirect(0x41f130, "ResetKeyState");
redirect(0x45aa70, "OpenSceneResource");
redirect(0x45ab7e, "LocateSceneResource");
redirect(0x45bdc5, "OpenLooseResource");
redirect(0x45f4a5, "StartupWindowError");
redirect(0x469692, "ValidateDriveChoices");
redirect(0x46ea29, "ShowMagneticSequence");
redirect(0x50ad32, "LinkSceneSequences");

redirect(0x40d810, "ShowHintPrompt");
redirect(0x45daea, "DismissMovieDialog");
redirect(0x468184, "CacheVisibleInventory");
redirect(0x469130, "InitSettingsRecord");
discardUnwind(0x530ad8, 0x444153, 0x4445a3);

redirect(0x4027d5, "FillDriveLabels");
redirect(0x402a4e, "DrivePageCommand");

redirect(0x416246, "VideoPageKey");
redirect(0x478365, "ShowMoviePanel");
redirect(0x4c83f8, "SuspendGameWindows");
redirect(0x4c84da, "ResumeGameWindows");
discardUnwind(0x531b10, 0x47c9b4, 0x47cde5);

redirect(0x4682f9, "MarkVisibleInventory");
redirect(0x487ae3, "SetStreamPalette");
redirect(0x508e57, "CloseSceneStream");

// Scene failures follow the host's normal exception and opt-in dump policy.
// The old filter skipped faulting instructions using obsolete map addresses.
unfix(0x52c6dc);
unfix(0x52c6e0);
fill(0x52c6d8, 12, 0);

redirect(0x41f39e, "WaitPuzzleInput");

redirect(0x4f4179, "AttachViewDisplay");
redirect(0x4f443c, "StoreViewPosition");
redirect(0x4f572e, "CloseSceneView");
redirect(0x4f659b, "SceneTriangleWeights");
redirect(0x4f6cd7, "PickScenePoint");
redirect(0x4f7f4f, "ResetScenePlayback");

redirect(0x4f66c3, "ScenePolygonContains");
redirect(0x4f6898, "FindSceneObject");
redirect(0x4f6de2, "ResizeSceneView");
discardUnwind(0x5337f0, 0x50a6d8, 0x50a835);

redirect(0x509ed3, "LoadSceneImages");
redirect(0x50a053, "LoadSceneDirectory");
redirect(0x50a6d8, "LoadSceneMotion");
redirect(0x50ce87, "CombineSceneMasks");
redirect(0x50d0f5, "CollectSceneRegions");
discardUnwind(0x5338a8, 0x50c088, 0x50c861);
discardUnwind(0x533850, 0x50ae9d, 0x50b1ae);

redirect(0x50ae9d, "RefreshSceneRegions");
redirect(0x50c088, "ReleaseSceneResources");

redirect(0x50f88c, "ProjectDepthFaces");
redirect(0x50fef7, "ProjectFlatFaces");

redirect(0x511901, "AdvanceSceneTexture");
redirect(0x514711, "ClassifySceneBounds");

redirect(0x5142f0, "LoadRegionTree");
redirect(0x514adc, "VisitRegionTree");
redirect(0x515b45, "ComputeFacePlane");
redirect(0x515ffc, "InsertSceneMesh");
discardUnwind(0x533818, 0x50a835, 0x50ad32);

redirect(0x50a835, "InitSceneRegions");
redirect(0x51506e, "SplitSceneFace");

redirect(0x4437af, "ReadMovieText");
redirect(0x49aad8, "StartVoiceCaption");
redirect(0x49ac17, "ClearVoiceCaption");
redirect(0x49ad95, "DrawVoiceCaption");
redirect(0x49b076, "DrawVoiceToCanvas");
redirect(0x49c519, "AppendTranscript");
redirect(0x49cc9a, "SnapGridTarget");

redirect(0x43579c, "OrderBoardTiles");
redirect(0x48d3be, "AlignBoardTiles");
redirect(0x48d52d, "CheckTileSequence");
redirect(0x490999, "NearestOpenTarget");
redirect(0x492b59, "RailBounds");

redirect(0x4917d6, "ReadSaveRecord");
redirect(0x4979d5, "PaintLetterGrid");
redirect(0x497d0b, "FlashGridLetter");
redirect(0x497fb2, "OpenLetterGrid");

redirect(0x40a074, "RefreshTurnPanel");
redirect(0x40a5c0, "LeftTurnMarker");
redirect(0x40a9c7, "RightTurnMarker");
redirect(0x40adce, "InitTurnBoard");

redirect(0x4ea0ed, "WrapControlLine");
redirect(0x4eaab3, "DragHorizontalScroll");

redirect(0x4e44d9, "ListNavigationKey");
redirect(0x4e870c, "ScoreDeviceCandidate");
discardUnwind(0x531178, 0x45e956, 0x45ea75);

redirect(0x42ee79, "PlaceChoiceList");
redirect(0x430f6a, "SnapAreaToAnchor");
redirect(0x45e956, "ShowSceneMovie");
redirect(0x4d0207, "EntryPositionAt");

redirect(0x40f0a6, "ClearPanelMark");
redirect(0x450221, "PresentScriptChoices");
redirect(0x451b47, "RepeatScriptSound");
redirect(0x46baa3, "SortSaveColumn");

redirect(0x417208, "PressDomino");
redirect(0x446d23, "InitializeGameState");
redirect(0x4ccd04, "RecolorControlImage");

redirect(0x4271de, "LoadTravelFlags");
redirect(0x441bf8, "FocusChildAtPoint");
redirect(0x46e746, "TracePuzzleOutline");

redirect(0x4106b0, "RecordPositionSample");
redirect(0x42b069, "GameWindowMessage");

redirect(0x462d58, "ResetGameSession");
redirect(0x4631d5, "SetStartupCanvas");

redirect(0x40fb53, "PaintPanelAnswer");
redirect(0x422d37, "DrawPuzzleLetters");
redirect(0x43aca0, "RestoreSliderTrack");
redirect(0x45073f, "PlayCyclicNarration");

redirect(0x41bc4a, "DrawElapsedHours");
redirect(0x4dc510, "ConfigureScrollRange");
discardUnwind(0x530be8, 0x447500, 0x44770c);

redirect(0x40646a, "PositionDockPane");
redirect(0x447500, "InitActionLabel");

redirect(0x44777e, "PaintActionLabel");
redirect(0x44c19d, "ShowPanelMarks");
redirect(0x44c683, "RunMarkPanel");
discardUnwind(0x530748, 0x4359d2, 0x435dae);

redirect(0x4359d2, "PlayPuzzleNarration");
discardUnwind(0x533790, 0x507a4e, 0x507ec1);

redirect(0x4547a4, "ClearPageArea");
redirect(0x507a4e, "LoadSceneTextureIndex");
redirect(0x508f13, "ReopenSceneTextures");
discardUnwind(0x533878, 0x50b88f, 0x50c088);

redirect(0x50b88f, "InitializeRoomResources");
discardUnwind(0x5337b8, 0x50a19d, 0x50a6d8);
discardUnwind(0x5338e0, 0x50c861, 0x50ce55);
discardUnwind(0x533768, 0x507120, 0x507a4e);
discardUnwind(0x5335e8, 0x4f3ea0, 0x4f40f2);

redirect(0x4f3ea0, "CreateRoomView");
redirect(0x4f4582, "ApplyRoomPosition");
discardUnwind(0x5334e0, 0x4f06db, 0x4f0a6b);
discardUnwind(0x533610, 0x4f49f2, 0x4f572e);
discardUnwind(0x533640, 0x4f585a, 0x4f6371);

redirect(0x4f49f2, "EnterRoomView");
redirect(0x4f585a, "RestoreRoomView");

redirect(0x4e2a00, "PaintListControl");
redirect(0x4e9768, "AppendWrappedRows");
discardUnwind(0x5332a0, 0x4e17bc, 0x4e1f0d);

redirect(0x4e17bc, "InitPointerStyle");
discardUnwind(0x531d40, 0x4848e0, 0x484c94);

redirect(0x4848e0, "LoadPanelArt");

redirect(0x4e0adb, "PaintDropdownSelection");

redirect(0x4dd4cd, "PaintVerticalScroll");
redirect(0x4ddc2b, "PaintUpArrow");
discardUnwind(0x530668, 0x42f600, 0x42fe13);

redirect(0x42f600, "ExamineInventoryItem");
redirect(0x42ff44, "ApplyExamination");

redirect(0x496d82, "PlayFilmSequence");
redirect(0x4982ed, "TypeGridLetter");
discardUnwind(0x531150, 0x45dc94, 0x45e912);
discardUnwind(0x5311a0, 0x45eb42, 0x45ee55);

redirect(0x45dc94, "PresentSceneMovie");
redirect(0x45eb42, "PrepareMovieBackdrop");

redirect(0x45c876, "TickDialogFilm");
redirect(0x45d372, "MoviePauseKey");
redirect(0x45d7ab, "ReopenDialogFilm");
discardUnwind(0x531ef0, 0x48e66e, 0x48ede6);

redirect(0x48e66e, "SelectMovieCaption");
discardUnwind(0x52fdc8, 0x40da3f, 0x40dce9);

redirect(0x407da2, "PlayStudioLogo");
redirect(0x40da3f, "InitHintBook");
redirect(0x40e163, "SelectClueControl");
redirect(0x40f555, "PaintCluePage");

redirect(0x410d4c, "PaintBrainActor");
redirect(0x4116dc, "PaintBrainTarget");
redirect(0x4119f6, "PaintBrainPointer");

redirect(0x4174b0, "HighlightDomino");
redirect(0x417cb0, "PlaceDomino");

redirect(0x419d6f, "UpdateAtmButtons");
redirect(0x41a528, "PaintGearFrame");
discardUnwind(0x530100, 0x41b6c0, 0x41bb52);
discardUnwind(0x530150, 0x41cd40, 0x41d311);

redirect(0x41b6c0, "CreatePuzzleReadout");
redirect(0x41c2a3, "PaintPuzzleReadout");
redirect(0x41cd40, "InitGamePanels");

redirect(0x41ea3b, "ShowChapterArtwork");
redirect(0x427e69, "PaintMeridiem");
discardUnwind(0x5305a0, 0x42c220, 0x42c50a);

redirect(0x42c220, "InitResponsePanel");
redirect(0x42e69f, "ChooseDialogRow");
redirect(0x433009, "ConstrainDraggedPiece");
redirect(0x4333ff, "AvoidPuzzleReadout");
redirect(0x433c12, "MovePickedPiece");

redirect(0x423119, "PressEntryKey");
discardUnwind(0x530a38, 0x442992, 0x442d4f);

redirect(0x442992, "SpeechInstructions");
redirect(0x451fec, "ScriptMovie");
redirect(0x452222, "BeginScriptVoice");
redirect(0x45244b, "ModalScriptVoice");
discardUnwind(0x530f88, 0x456808, 0x456a90);

redirect(0x441d75, "SpeechPanelTick");
redirect(0x449abf, "PollInspection");
redirect(0x456808, "AnimateCodePage");
redirect(0x47e2bc, "DragNavigationAxis");

redirect(0x4555de, "TypePageAnswer");
redirect(0x455baa, "EditPageAnswer");

redirect(0x45499e, "PaintAnswerPage");
redirect(0x456f94, "PaintTabFace");
redirect(0x457380, "SelectMenuNote");
redirect(0x4772c6, "PaintChoiceNotes");
redirect(0x47a10c, "DrawAnswerGlyph");

redirect(0x478d3a, "PaintCodeDigits");
redirect(0x47951f, "HighlightLetterBar");
redirect(0x4797c5, "ClearLetterBars");
redirect(0x47dd75, "ShowAxisCursor");

redirect(0x43a951, "PositionTravelThumb");
redirect(0x43bc2f, "TrackTravelThumb");
redirect(0x44b3d4, "MeasureInspectionCaption");
redirect(0x44d120, "WrapNoteRows");

redirect(0x43c35b, "PaintBagPane");
redirect(0x43dfc1, "MoveBagPointer");
redirect(0x43e5f3, "ReleaseBagPointer");
redirect(0x467400, "CombineBagItems");

redirect(0x4393ac, "FlashAnswer");
redirect(0x474da7, "DrawCircuitPath");
redirect(0x482cf6, "SelectRoomScript");
redirect(0x483563, "EnterRoomScript");
redirect(0x4cdecc, "SelectButtonFrame");

redirect(0x4d0ab6, "ChangeGamePointer");
redirect(0x4d2973, "PositionGamePointer");
redirect(0x4d3166, "MoveGamePointer");
redirect(0x4d39c1, "ShowGamePointer");
redirect(0x4d51a7, "AdvanceGamePointer");

redirect(0x4f8614, "StepCamera");

redirect(0x4f6fef, "DrawRoomFrame");

redirect(0x45a17a, "PaintBindingRow");
redirect(0x45a682, "SelectBindingRow");
redirect(0x493625, "RefreshBoardSprites");
redirect(0x495590, "TickBoardSprites");

redirect(0x4c0098, "ShadeViewBorder");
redirect(0x4c6ed9, "DispatchViewInput");

redirect(0x405333, "SlidePaneClosed");
redirect(0x47e700, "ShowAxisPane");
discardUnwind(0x5306a0, 0x4302f0, 0x430be3);
discardUnwind(0x5306f8, 0x431d51, 0x4325d9);

redirect(0x4302f0, "CreatePiecePuzzle");
redirect(0x431d51, "InitializeBoardPieces");
redirect(0x432605, "ShowBoardStatus");
redirect(0x43415d, "PaintPuzzleMatte");
discardUnwind(0x530438,0x424bb0,0x425265);
discardUnwind(0x530818,0x439f00,0x43a753);

redirect(0x424bb0, "InitCachePanel");
redirect(0x439f00, "InitTravelDialog");
discardUnwind(0x530460,0x42604a,0x42683b);

redirect(0x425552, "PaintTravelIcon");
redirect(0x42604a, "ShowTravelPicture");

redirect(0x469219, "CopyGameOptions");
redirect(0x46985b, "ReadGameOptions");
redirect(0x46a67a, "SaveGameOptions");

redirect(0x4710a6, "PaintCountPanel");
redirect(0x478428, "ShowNotebookBackdrop");
discardUnwind(0x530990,0x440340,0x440945);

redirect(0x440340, "CreatePlayScene");
discardUnwind(0x532e78,0x4c8b5f,0x4ca042);

redirect(0x4c8b5f, "BuildNormalArtwork");

redirect(0x4d61fe, "DrawRadioControl");

redirect(0x402dc3, "PaintControlArrow");

redirect(0x42c656, "AddResponseChoice");
redirect(0x480786, "ArrangeActionIcons");
discardUnwind(0x531340,0x4613a0,0x461ca7);

redirect(0x4613a0, "OpenGameDisplay");
redirect(0x461ca7, "CloseGameServices");
discardUnwind(0x531288,0x45f558,0x4613a0);
