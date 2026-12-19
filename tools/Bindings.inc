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

// Retire superseded routines and their relocations.
// Private text, vector, image and audio helpers without callers.
retire(0x422654, 0x422948);
retire(0x44a2ca, 0x44a44e);
retire(0x44e8eb, 0x44e92e);
retire(0x4636af, 0x463715);
retire(0x4639c2, 0x4639ff);
retire(0x463a4a, 0x463b28);
retire(0x463e7e, 0x463f47);
retire(0x46400d, 0x4640d3);
retire(0x464275, 0x46443d);
retire(0x4649d3, 0x464a26);
retire(0x464acb, 0x464b1a);
retire(0x464dd7, 0x464e23);
retire(0x464e23, 0x464ead);
retire(0x4650b7, 0x46510f);
retire(0x49e813, 0x49e854);
retire(0x49fb98, 0x49fc53);
retire(0x4a7272, 0x4a7473);
retire(0x4a7473, 0x4a75eb);
retire(0x4b0242, 0x4b04de);
retire(0x4b6c52, 0x4b6d9a);
retire(0x50e977, 0x50ea22);
retire(0x511aba, 0x511b87);
retire(0x5128e3, 0x5129d6);
retire(0x44d61b, 0x44d643);
retire(0x463dbe, 0x463df6);
retire(0x46443d, 0x4645ef);
retire(0x464668, 0x46477b);
retire(0x46490b, 0x46496f);
retire(0x464cca, 0x464ced);
retire(0x4855a0, 0x485636);
retire(0x4a34a8, 0x4a3a43);
retire(0x4ab73d, 0x4aba77);
retire(0x4b42a2, 0x4b434c);
retire(0x4f3ae8, 0x4f3b14);
// Shared SQSH decoder, memory and archive queue paths.
retire(0x4f3214, 0x4f32ed);
retire(0x4f33d6, 0x4f3588);
retire(0x4f3ac0, 0x4f3ae8);
retire(0x4f3b34, 0x4f3e91);
jump(0x4f3214, "QueueScene");
jump(0x4f33d6, "QueueSpeech");

retire(0x45ae63, 0x45b040); // optical volume scan
retire(0x49ef6d, 0x49f06d); // CloseArchive
retire(0x49f06d, 0x49f162); // DeleteArchive
retire(0x51384d, 0x5138f1); // legacy key retiming
retire(0x513d74, 0x513d9b); // scene duration
retire(0x513e33, 0x514213); // scene play and update
retire(0x4fa701, methodBank);
removed.emplace_back(methodBank,methodBankEnd); // reject stale raster pointers, retain placed bodies
retire(0x500cd0, 0x500dc0); // software helpers
retire(0x500dc0, 0x5066c1); // D3D2 raster
retire(0x50678e, 0x506f30); // D3D2 texture conversion
retire(0x506f90, 0x506fd1); // texture format
retire(0x52f248, 0x52f2c0); // software dispatch
retire(0x462fb0, 0x4631d5); // retired display setup
retire(0x4e6908, 0x4e8321); // retired display setup
retire(0x4e83e6, 0x4e863f); // retired display setup
retire(0x4e89f0, 0x4e957b); // retired display setup
retire(0x4ad44c, 0x4ad590); // retired display setup
retire(0x43fc0d, 0x43ff49); // inventory save and restore
retire(0x43fff1, 0x440177); // inventory room redraw
// Keep the imported video flags and caption delay. A missing device
// index must not trigger MCI driver discovery or rewrite those flags.
retire(0x415fac, 0x416124); // VideoInit still occupies the entry
retire(0x428b30, 0x429075);
retire(0x4292c6, 0x42a124); // device list parser and registry discovery
retire(0x530528, 0x530550); // parser unwind records
retire(0x42a124, 0x42a780); // SoftPEG device configuration and restore
retire(0x496950, 0x496d82); // legacy movie capability and matte setup
retire(0x44d6c0, 0x44e8eb); // Video for Windows player
retire(0x49d994, 0x49da0c); // AVI imports
retire(0x46ee70, 0x470ce9); // Smacker player
retire(0x436065, 0x439141); // MCI and legacy DVD device management
retire(0x529f51, 0x529f96); // Steam DVD and canvas detours
// One JPEG loader owns marker dispatch, block expansion and color conversion.
retire(0x4ee2d0, 0x4ee874);
retire(0x4eed8b, 0x4eef78);
retire(0x4f0402, 0x4f06db);
retire(0x4ef0a9, 0x4ef1f8);
retire(0x4ef513, 0x4f0402);
jump(0x4ee2d0, "LoadJpegImage");
// Decode directly into the destination bitmap in GIF pass order.
retire(0x4db303, 0x4db52e);
retire(0x4f0fee, 0x4f12cc);
retire(0x4f13b6, 0x4f15b3);
jump(0x4db303, "LoadGifImage");
retire(0x4f3745, 0x4f3900); // legacy refill worker
// Local mixer session and its two original constructor unwind actions.
retire(0x4f15c0, 0x4f1e1d);
retire(0x533518, 0x533548);
retire(0x4f2e28, 0x4f316b);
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

// Unused services and calls made directly by the score host.
retire(0x49dbcb, 0x49dbe1);
retire(0x49dd3a, 0x49dd56);
retire(0x49e3a6, 0x49e3bc);
retire(0x49e43b, 0x49e45c);
retire(0x49e588, 0x49e59e);
retire(0x49e5c6, 0x49e5e3);
retire(0x49e5e3, 0x49e600);
retire(0x49e600, 0x49e621);

retire(0x49db3a, 0x49dbcb); // unused sound API
retire(0x49dbe1, 0x49dd3a); // unused sound API
retire(0x49dd56, 0x49e1ef); // unused sound API
retire(0x49e210, 0x49e278); // unused sound API
retire(0x49e299, 0x49e32d); // unused sound API
retire(0x49e3d9, 0x49e3fe); // unused sound API
retire(0x49e45c, 0x49e4f3); // unused sound API
retire(0x49e510, 0x49e588);
retire(0x49e59e, 0x49e5c6); // driver startup // unused sound API
retire(0x49e621, 0x49e758); // unused sound API
retire(0x49e784, 0x49e7df); // unused sound API
retire(0x5411a0, 0x541f8c); // dynamic sound lookup
retire(0x541fb0, 0x541fbc); // SOS library name
retire(0x49da10, 0x49db3a); // score DLL lifecycle
retire(0x446ebf, 0x447041); // script event clock
retire(0x40d79a, 0x40d7c4); // replaced by the host adapter below
retire(0x4166da, 0x416704); // replaced by the host adapter below
retire(0x43f525, 0x43f61d); // replaced by the host adapter below
retire(0x47d158, 0x47d182); // replaced by the host adapter below
retire(0x4871bb, 0x4871e8); // replaced by the host adapter below
retire(0x49a8d2, 0x49a8fc); // replaced by the host adapter below
retire(0x50e4b8, 0x50e519); // replaced by the host adapter below
// Unreferenced destructors and their private unwind records.
retire(0x4f3a5e, 0x4f3abd);
retire(0x5335c0, 0x5335e8);
retire(0x51187d, 0x5118dc);
retire(0x5339a0, 0x5339c8);
retire(0x513568, 0x5135d0);
retire(0x5339f0, 0x533a18);
// Unreferenced constructors and their private unwind records.
retire(0x468e50, 0x468edd);
retire(0x531408, 0x531430);
retire(0x4f3942, 0x4f3a5e);
retire(0x533598, 0x5335c0);
retire(0x5117e1, 0x51187d);
retire(0x533978, 0x5339a0);
// Unused entry points and their private unwind records.
retire(0x42b730, 0x42c217);
retire(0x530578, 0x5305a0);
retire(0x444d60, 0x444e32);
retire(0x530b48, 0x530b70);
retire(0x44cf92, 0x44d080);
retire(0x530e68, 0x530e90);
retire(0x4b7794, 0x4b785c);
retire(0x5324b0, 0x5324d8);
retire(0x4b798e, 0x4b7a1c);
retire(0x532528, 0x532550);
retire(0x4b8cee, 0x4b8d7c);
retire(0x532668, 0x532690);
retire(0x4b98d0, 0x4b995e);
retire(0x532780, 0x5327a8);
retire(0x4ba59e, 0x4ba634);
retire(0x5328e8, 0x532910);
retire(0x4bb52e, 0x4bb5bc);
retire(0x532a28, 0x532a50);
retire(0x4be12c, 0x4be1c8);
retire(0x532b18, 0x532b40);
retire(0x4be1c8, 0x4be256);
retire(0x532b40, 0x532b68);
retire(0x4be256, 0x4be2e4);
retire(0x532b68, 0x532b90);
retire(0x4e9624, 0x4e96f8);
retire(0x5333a0, 0x5333c8);
retire(0x50e09a, 0x50e38e);
retire(0x533950, 0x533978);
retire(0x513450, 0x513568);
retire(0x5339c8, 0x5339f0);
// Private helpers left behind by the old rendering, sound and network paths.
retire(0x42475b, 0x4247ff);
retire(0x434c19, 0x434dc4);
retire(0x4428e2, 0x442992);
retire(0x443253, 0x4437af);
retire(0x44caa0, 0x44ce12);
retire(0x44ce7e, 0x44cf20);
retire(0x463b28, 0x463c4e);
retire(0x463d11, 0x463dbe);
retire(0x464c09, 0x464cca);
retire(0x4737b3, 0x47382f);
retire(0x478293, 0x4782cf);
retire(0x484ea7, 0x484f0f);
retire(0x488088, 0x48862d);
retire(0x491181, 0x491286);
retire(0x49b37e, 0x49b667);
retire(0x49c633, 0x49c7cb);
retire(0x4a0d15, 0x4a0dd7);
retire(0x4a2eb6, 0x4a34a8);
retire(0x4b31f0, 0x4b3c9d);
retire(0x4b99ec, 0x4b9a07);
retire(0x4d4d24, 0x4d4d5a);
retire(0x4fa03b, 0x4fa299);
retire(0x511b87, 0x511c51);
retire(0x51254a, 0x5125c2);
retire(0x512740, 0x512831);
retire(0x519d70, 0x519d8a);
retire(0x51b0c1, 0x51b0dc);
retire(0x51ba30, 0x51bbb0);
retire(0x5216e0, 0x52171e);
retire(0x527811, 0x529d44);
// No remaining caller after removal of the legacy helper chains.
retire(0x423940, 0x423950);
retire(0x42fe13, 0x42fe29);
retire(0x463720, 0x463755);
retire(0x4645ef, 0x464610);
retire(0x464610, 0x464668);
retire(0x4648c4, 0x46490b);
retire(0x47382f, 0x47386f);
retire(0x480522, 0x48054e);
retire(0x48cb06, 0x48cb41);
retire(0x49c881, 0x49c8d8);
retire(0x5125c2, 0x512610);
retire(0x513350, 0x5133ae);
retire(0x513415, 0x513450);
retire(0x517176, 0x5171a1);
// Former private factories and their exception cleanup tables.
retire(0x444e32, 0x444f20);
retire(0x530b70, 0x530b98);
retire(0x483940, 0x483b8f);
retire(0x531cb8, 0x531ce8);
retire(0x4b6870, 0x4b6c52);
retire(0x532428, 0x532460);
retire(0x5170e0, 0x517176);
retire(0x533a18, 0x533a40);
retire(0x4635a0, 0x4636af); // old memory budget probe
retire(0x5131a4, 0x5132c4); // retired rasterizer diagnostics
retire(0x5175e0, 0x517603); // banked video memory
// Linear animation frames no longer use global cursors or row dispatch tables.
retire(0x516920, 0x5170d1);
retire(0x517603, 0x5182d5);
retire(0x561ba6, 0x561c26);
jump(0x5169bd, "ReadAnimationFrame");
// Unused raster operations and related arithmetic.
// The client passes the original INI path. The settings service
// decides whether this belongs to the current user or a game resource.
retire(0x44b870, 0x44bc63);
retire(0x44bc73, 0x44bc93);
jump(0x44b870, "ReadProfileNumber");
jump(0x44b953, "ProfileString");
jump(0x44b981, "ProfileWrite");
jump(0x44b9a7, "WriteProfileNumber");
jump(0x44ba24, "ReadProfileOption");
jump(0x44bc20, "WriteProfileHex");
jump(0x44bc73, "FlushSettings");

retire(0x484d6d, 0x484ea7);
retire(0x4a5093, 0x4a5dba);
retire(0x4a8a40, 0x4a92cd);
retire(0x4a9c4b, 0x4ab144);
retire(0x4aba77, 0x4ac963);
retire(0x4acc02, 0x4ad44c);
retire(0x4ae1d0, 0x4ae1ee);
retire(0x4ae1f0, 0x4ae213);
retire(0x4ae220, 0x4ae24c);
retire(0x4ae250, 0x4ae2af);
retire(0x4ae6c3, 0x4aebe7);
retire(0x4af110, 0x4b0242);
retire(0x4b04de, 0x4b1be6);
retire(0x4b3ca0, 0x4b3ccb);
retire(0x4b3d30, 0x4b3d59);
retire(0x4b3d60, 0x4b3da5);
retire(0x4b3db0, 0x4b3dd6);
retire(0x4b3de0, 0x4b3e06);
retire(0x4b3e10, 0x4b3e66);
retire(0x4b3e70, 0x4b3ea3);
retire(0x4b3eb0, 0x4b3ef9);
retire(0x4b3f00, 0x4b3f2d);
retire(0x4b495d, 0x4b590d);
retire(0x51ac40, 0x51aca0);
// Legacy startup checker and unused polygon scan paths.
retire(0x415188, 0x4151ba);
retire(0x45a9fe, 0x45aa28);
retire(0x465170, 0x465196);
retire(0x465200, 0x466fe3);
retire(0x480102, 0x480154);
retire(0x4a4256, 0x4a4343);
retire(0x4a476d, 0x4a4954);
retire(0x4b1c3b, 0x4b2cd1);
retire(0x4b2d26, 0x4b30f1);
retire(0x4bc1bc, 0x4bc475);
retire(0x4ed8d0, 0x4eda08); // window tick divider
retire(0x4eda63, 0x4edb69); // window timer arithmetic
retire(0x4edd4d, 0x4ede04); // window timer arithmetic

// Private entry points with no callers, exported names or dispatch references.
retire(0x414e03, 0x414e73); // AudioResult and adjacent helpers
retire(0x415347, 0x4153ae); // AudioTimerDialog
retire(0x4224f4, 0x422654); // AviMovieEvents::setFrame and adjacent helpers
retire(0x422948, 0x422a99); // PositionedMovieEvents::move and adjacent helpers
retire(0x45ad8d, 0x45ae63); // checkRequiredMedia
retire(0x45f455, 0x45f479); // RestoreGameDisplay
retire(0x463755, 0x4639c2); // FixedVector::equal and adjacent helpers
retire(0x4639ff, 0x463a4a); // FixedVector::set
retire(0x463c4e, 0x463d11); // FixedPlaneLength
retire(0x463df6, 0x463e7e); // FixedVectorFromSpherical and adjacent helpers
retire(0x463f47, 0x46400d); // FixedVector::rotateY
retire(0x4640d3, 0x464275); // fixed-vector helper and adjacent helpers
retire(0x46477b, 0x4648c4); // FixedMatrix::Multiply and adjacent helpers
retire(0x46496f, 0x4649d3); // RetailVector::different
retire(0x464a95, 0x464acb); // RetailVector::dot
retire(0x464b1a, 0x464c09); // RetailVector::minus and adjacent helpers
retire(0x464da8, 0x464dd7); // NormalizedVector
retire(0x464ead, 0x4650b7); // DoubleVector::rotateY and adjacent helpers
retire(0x46510f, 0x46516b); // HeadingBetween
retire(0x46a5ba, 0x46a67a); // VideoConfig::ReadMpegSetting
retire(0x48597d, 0x485b0a); // CopyDiscFile
retire(0x49b804, 0x49b831); // PairedTriples::getSecond
retire(0x49e854, 0x49e8e3); // PackPalette565 and adjacent helpers
retire(0x49f4c4, 0x49f57a); // FontArchiveReader::ReadMemberField
retire(0x49faa6, 0x49fb98); // FontArchiveReader::ReadWholeMember
retire(0x49fc6d, 0x49fccb); // ArchiveHook499959 and adjacent helpers
retire(0x4a0511, 0x4a05a7); // ArchiveList::ListPaths
retire(0x4a0a87, 0x4a0c19); // ArchiveList::Append and adjacent helpers
retire(0x4a0dd7, 0x4a0e19); // ArchiveList::Last
retire(0x4a0f72, 0x4a1031); // ArchiveList::Index and adjacent helpers
retire(0x4a762c, 0x4a766d); // FontBitmapSurface::DrawAntialiasedText
retire(0x4b43bf, 0x4b443b); // AAFont::PairWidth
retire(0x4b4505, 0x4b45d3); // AAFont::LabelWidth
retire(0x4b48df, 0x4b495d); // AAFont::DrawLabel
retire(0x4b6d9a, 0x4b6eab); // Font::ReleaseCached and adjacent helpers
retire(0x4b7509, 0x4b7643); // AreaRect::Union
retire(0x4b7a1c, 0x4b7a37); // unused surface identity
retire(0x4b8d7c, 0x4b8d97); // unused surface identity
retire(0x4ba634, 0x4ba64f); // unused surface identity
retire(0x4bb5bc, 0x4bb5d7); // unused surface identity
retire(0x4be2e4, 0x4be2ff); // unused surface identity
retire(0x4be367, 0x4be3bd); // PixelIntensity::IsBright
retire(0x4d4cee, 0x4d4d24); // CursorPresentation::LeftButtonDown
retire(0x4d4e18, 0x4d4eb4); // CursorPresentation::ButtonToggled
retire(0x4d4f30, 0x4d4fc9); // CursorPresentation::WindowAt
retire(0x4d5178, 0x4d51a7); // CursorPresentation::IsHidden
retire(0x4d5aac, 0x4d5b9f); // CursorPresentation::CursorRect
retire(0x4dae81, 0x4dafc2); // ui-misc helper
retire(0x4db09a, 0x4db11d); // ui-misc helper
retire(0x4f3b14, 0x4f3b33); // ConfigurePackedAudioValue
retire(0x4f9dd9, 0x4fa03b); // travel-rooms-and-texture-gradients helper
retire(0x511a98, 0x511aba); // SetIdentity
retire(0x512414, 0x51245a); // SceneMatrix::Translate
retire(0x51265e, 0x5126fa); // SceneMatrix::RotateZ and adjacent helpers
retire(0x512831, 0x5128e3); // Matrix4::Project
retire(0x512a96, 0x512f60); // rotateBasis and adjacent helpers
retire(0x5163d0, 0x516537); // triangleNormal and adjacent helpers
retire(0x527566, 0x527572); // DDRAW.dll!DirectDrawEnumerateA and adjacent helpers
retire(0x5277c0, 0x527811); // SetRasterBuffers and adjacent helpers
retire(0x529d50, 0x529dad); // FillRasterRect16
retire(0x529db0, 0x529dfe); // SnapRasterVertices


// Private helpers without callers or address references.
retire(0x44d0f0, 0x44d120); // text list setter
retire(0x473bd5, 0x473beb); // empty callback
retire(0x49c4d9, 0x49c519); // list reset and repaint
retire(0x49fc53, 0x49fc6d); // font archive stub
retire(0x4f48ac, 0x4f48de); // scaled value helper
retire(0x4f49a3, 0x4f49d3); // scaled value queries
retire(0x4f93f9, 0x4f9413); // empty result
retire(0x4f9dc0, 0x4f9dd9); // empty constructor
retire(0x50d2b0, 0x50d46a); // file serialization helpers
retire(0x512fba, 0x512fd9); // record initializer
retire(0x5135d0, 0x51366b); // track timing setter
retire(0x513caa, 0x513d45); // track cursor initializer
retire(0x514908, 0x514957); // camera assignment
retire(0x5167f2, 0x516887); // matrix vector product
retire(0x51b25a, 0x51b264); // atan2 dispatch stub
retire(0x51b4e0, 0x51b532); // fputs

retire(0x423a1e, 0x423a84); // segment validity check
retire(0x4243ca, 0x424414); // heap hooks
retire(0x4249b7, 0x424b65); // heap reporting
retire(0x426a20, 0x426a60); // slot cleanup
retire(0x432f35, 0x432f84); // archive record reader
retire(0x4417cf, 0x44181e); // archive record reader
retire(0x44739a, 0x4473f1); // point record setup
retire(0x44ce12, 0x44ce7e); // angle calculation
retire(0x44d5b0, 0x44d5f1); // list style
retire(0x44d643, 0x44d66d); // list data setter
retire(0x464a26, 0x464a95); // vector arithmetic
retire(0x464ced, 0x464da8); // vector normalization
retire(0x473283, 0x4735e5); // raster and cursor helpers
retire(0x47367a, 0x4737b3); // unused private helper
retire(0x47386f, 0x4739cc); // raster record helpers
retire(0x473a10, 0x473a72); // unused private helper
retire(0x48862d, 0x48866c); // pixel conversion
retire(0x49e7e0, 0x49e813); // palette packing
retire(0x4a0e72, 0x4a0ed3); // archive iteration
retire(0x4a4343, 0x4a476d); // matrix operations
retire(0x4b590d, 0x4b5989); // font blending
retire(0x50d835, 0x50d94b); // track transforms
retire(0x5133ae, 0x513415); // object construction
retire(0x513ae5, 0x513caa); // camera transform

// Direct calls and jumps. Resolve native targets from the current linker map.
jump(0x45ae63, "LocalVolumes");
jump(0x49ef6d, "CloseArchive");
jump(0x49f06d, "DeleteArchive");
jump(0x43fc0d, "DragShow");
jump(0x43fd55, "DragMove");

// Mixer operations take the playback lock at the public entry point.
retire(0x4f1f54, 0x4f23bd);
jump(0x4f1f54, "PrepareRoom");
jump(0x4f21de, "PrepareSpeech");
retire(0x4f24af, 0x4f258e);
retire(0x4f266d, 0x4f26ed);
retire(0x4f28c4, 0x4f2984);
retire(0x4f2a74, 0x4f2e28);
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

// Remaining fixed instructions and constants, with expected input bytes.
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
retire(0x51245a, 0x51254a);
retire(0x51366b, 0x51384d);
retire(0x5138f1, 0x513ae5);
redirect(0x51245a, "RotateCameraX");
redirect(0x5124d2, "RotateCameraY");
redirect(0x51366b, "ChannelTransform");
redirect(0x5138f1, "SpatialTransform");

// View callbacks and resume-slot operations.
retire(0x407add, 0x407b20);
redirect(0x407add, "StartSceneView");
retire(0x407d73, 0x407da2);
redirect(0x407d73, "CancelSceneDrag");
retire(0x414dd1, 0x414e03);
redirect(0x414dd1, "ShowMusicError");
retire(0x45f479, 0x45f4a5);
redirect(0x45f479, "ReleaseGameView");
retire(0x491138, 0x491181);
redirect(0x491138, "RestoreResumeSlot");
retire(0x491a41, 0x491a9a);
redirect(0x491a41, "StoreResumeSlot");
retire(0x49ba40, 0x49ba60);
redirect(0x49ba40, "RefreshSpeech");
retire(0x4c7a2b, 0x4c7a71);
redirect(0x4c7a2b, "FinishWindowPaint");
retire(0x4cab88, 0x4cabb8);
redirect(0x4cab88, "SetButtonImage");
retire(0x4d398f, 0x4d39c1);
redirect(0x4d398f, "ReadCursorPosition");
retire(0x4d4eb4, 0x4d4eee);
redirect(0x4d4eb4, "LimitCursor");
retire(0x43ff49, 0x43fff1);
redirect(0x43ff49, "FinishInventoryDrag");

// View construction.
discardUnwind(0x530248, 0x41f722, 0x41f7b1);
retire(0x41f722, 0x41f7b1);
redirect(0x41f722, "InitDialog1010");
discardUnwind(0x530298, 0x41fc51, 0x41fce0);
retire(0x41fc51, 0x41fce0);
redirect(0x41fc51, "InitDialog1009");
discardUnwind(0x531a48, 0x47b7c0, 0x47b840);
retire(0x47b7c0, 0x47b840);
redirect(0x47b7c0, "InitFixedDialog");
discardUnwind(0x532ac8, 0x4be000, 0x4be094);
retire(0x4be000, 0x4be094);
redirect(0x4be000, "InitIndexedCanvas");
discardUnwind(0x532af0, 0x4be094, 0x4be12c);
retire(0x4be094, 0x4be12c);
redirect(0x4be094, "InitIndexedCanvasRows");
discardUnwind(0x531120, 0x45c766, 0x45c7ea);
retire(0x45c766, 0x45c7ea);
redirect(0x45c766, "FinishMovieDialog");
discardUnwind(0x530bc0, 0x4460b0, 0x446130);
retire(0x4460b0, 0x446130);
redirect(0x4460b0, "DeleteDialog");
discardUnwind(0x5302e8, 0x41ffe6, 0x4200b5);
retire(0x41ffe6, 0x4200b5);
redirect(0x41ffe6, "InitHelpView");
discardUnwind(0x5305f0, 0x42f160, 0x42f250);
retire(0x42f160, 0x42f250);
redirect(0x42f160, "InitOptionsView");
discardUnwind(0x532238, 0x49bad0, 0x49bbbc);
retire(0x49bad0, 0x49bbbc);
redirect(0x49bad0, "InitFullView");
discardUnwind(0x5322b0, 0x49c7cb, 0x49c881);
retire(0x49c7cb, 0x49c881);
redirect(0x49c7cb, "OpenFullView");
discardUnwind(0x532bb8, 0x4be510, 0x4be5ae);
retire(0x4be510, 0x4be5ae);
redirect(0x4be510, "NewIndexedCanvas");
discardUnwind(0x52fba0, 0x402600, 0x40276d);
retire(0x402600, 0x40276d);
redirect(0x402600, "InitImageMenu");
discardUnwind(0x531ac0, 0x47c390, 0x47c4fe);
retire(0x47c390, 0x47c4fe);
redirect(0x47c390, "InitProfileMenu");

// Puzzle resources.
discardUnwind(0x530720, 0x432dee, 0x432f35);
retire(0x432dee, 0x432f35);
redirect(0x432dee, "LoadPanelCue");
discardUnwind(0x530a10, 0x441688, 0x4417cf);
retire(0x441688, 0x4417cf);
redirect(0x441688, "LoadPatternCue");
discardUnwind(0x5320a8, 0x494962, 0x494aa9);
retire(0x494962, 0x494aa9);
redirect(0x494962, "LoadTileCue");
discardUnwind(0x5306d0, 0x430be3, 0x430f6a);
retire(0x430be3, 0x430f6a);
redirect(0x430be3, "FinishScenePanel");
discardUnwind(0x5309c0, 0x440945, 0x440bb1);
retire(0x440945, 0x440bb1);
redirect(0x440945, "FinishPatternScreen");
discardUnwind(0x532030, 0x492180, 0x4923f8);
retire(0x492180, 0x4923f8);
redirect(0x492180, "FinishTileScreen");

// Session actions.
retire(0x414cfd, 0x414db2);
redirect(0x414cfd, "ShutdownScore");
retire(0x42a8d8, 0x42a94e);
redirect(0x42a8d8, "PumpPanel");
retire(0x43c0f5, 0x43c180);
redirect(0x43c0f5, "CancelOverlay");
retire(0x453d03, 0x453d5c);
redirect(0x453d03, "DispatchScriptAction");
retire(0x46285d, 0x4628e9);
redirect(0x46285d, "FreeViewResources");
retire(0x462eea, 0x462fb0);
redirect(0x462eea, "ExitSession");
retire(0x490800, 0x49086f);
redirect(0x490800, "OpenGraphicsLibrary");

// The retired MMX registrar only published a kernel if the detector
// returned nonzero. The shipped detector always cleared that flag.
CHECK(game.read(0x55e508-base)==0 && game.read(0x52e338-base)==0x4ba6b7);
CHECK(relocs.count(0x52e338-base));
pointer(0x52e338, "Noop");
retire(0x4ba6b7, 0x4ba732);
retire(0x55e94c, 0x55e98c);
retire(0x4be790, 0x4beaae);

// Retired scan templates and their alignment gap.
retire(0x4bc475, 0x4bdfa6);
retire(0x4bdfb0, 0x4bdff7);

// Mesh edges.
retire(0x510781, 0x51086f);
redirect(0x510781, "OutsideEdgeList");
retire(0x511029, 0x511103);
redirect(0x511029, "CrossingDistance");
retire(0x511103, 0x5111e6);
redirect(0x511103, "IntersectDistance");

// Game heap.
retire(0x42445e, 0x42475b);
redirect(0x42445e, "GameAllocate");
retire(0x4247ff, 0x4249a7);
redirect(0x4247ff, "GameRelease");

// Only the top-level allocation and release APIs are called externally.
retire(0x423ae1, 0x423ce9);
retire(0x423ce9, 0x423e2b);

// Dialog actions.
retire(0x4141b0, 0x41424c);
redirect(0x4141b0, "RunPuzzleAction");
discardUnwind(0x530640, 0x42f2b8, 0x42f360);
retire(0x42f2b8, 0x42f360);
redirect(0x42f2b8, "NamedOptions");
retire(0x43a893, 0x43a951);
redirect(0x43a893, "TravelClick");
retire(0x45b040, 0x45b0d1);
redirect(0x45b040, "ReportFileError");
discardUnwind(0x532be0, 0x4c0d51, 0x4c0e1f);
retire(0x4c0d51, 0x4c0e1f);
redirect(0x4c0d51, "WindowMessageDialog");
discardUnwind(0x530770, 0x439150, 0x439236);
retire(0x439150, 0x439236);
redirect(0x439150, "InitBriefing");
retire(0x507040, 0x5070d3);
retire(0x47bec7, 0x47c0e6);
redirect(0x47bec7, "ProfileClick");
retire(0x47c0e6, 0x47c203);
redirect(0x47c0e6, "ChooseProfile");
retire(0x47c203, 0x47c2d0); // unreachable alternate profile selector

// Puzzle playback.
retire(0x495f79, 0x496049);
redirect(0x495f79, "PlayTileCue");
retire(0x434812, 0x4348e2);
redirect(0x434812, "PlayPanelCue");
retire(0x44273c, 0x44280c);
redirect(0x44273c, "PlayPatternCue");
discardUnwind(0x530798, 0x439236, 0x439319);
retire(0x439236, 0x439319);
redirect(0x439236, "CloseSharedImageDialog");
discardUnwind(0x5318e0, 0x479320, 0x4793f5);
retire(0x479320, 0x4793f5);
redirect(0x479320, "CloseItemDialog");
discardUnwind(0x532388, 0x49ea0e, 0x49eacb);
retire(0x49ea0e, 0x49eacb);
redirect(0x49ea0e, "CloseLockedDecoder");

// Room panels.
retire(0x41ddbe, 0x41df88);
redirect(0x41ddbe, "BeginRoomPan");
retire(0x41df88, 0x41e084);
redirect(0x41df88, "EndRoomPan");
retire(0x41e084, 0x41e239);
redirect(0x41e084, "MoveRoomPointer");
retire(0x41e46a, 0x41e57f);
redirect(0x41e46a, "FocusMainPanel");
retire(0x41e57f, 0x41e848);
redirect(0x41e57f, "ResetRoomPanels");
retire(0x412be1, 0x412ca4);
redirect(0x412be1, "ReadBrainLevels");
retire(0x471b2a, 0x471bfc);
redirect(0x471b2a, "NextAvailableChapter");

// Script panels.
retire(0x4c7601, 0x4c76b4);
redirect(0x4c7601, "FindWindowAtPoint");
retire(0x4e0965, 0x4e0a7a);
redirect(0x4e0965, "ComboCommand");
retire(0x453eca, 0x453f9a);
redirect(0x453eca, "SkipDistanceOperands");
retire(0x454269, 0x45434e);
redirect(0x454269, "RunSceneScript");
retire(0x455aa3, 0x455baa);
redirect(0x455aa3, "CluePageCommand");
retire(0x453bfa, 0x453d03);
redirect(0x453bfa, "PlayScriptSound");
retire(0x453f9a, 0x454138);
redirect(0x453f9a, "OpenScriptPanel");

// Selection dialogs.
discardUnwind(0x530cb0, 0x447edb, 0x448021);
retire(0x447edb, 0x448021);
redirect(0x447edb, "InitConfirmSelection");
discardUnwind(0x531480, 0x46d250, 0x46d360);
retire(0x46d250, 0x46d360);
redirect(0x46d250, "InitSavedSelection");
discardUnwind(0x530d08, 0x4480c3, 0x4481cd);
retire(0x4480c3, 0x4481cd);
redirect(0x4480c3, "ConfirmSelection");
retire(0x4789e7, 0x478aa3);
redirect(0x4789e7, "SetupKeyGraphics");
discardUnwind(0x5311c8, 0x45eea0, 0x45ef95);
retire(0x45eea0, 0x45ef95);
redirect(0x45eea0, "InitPassGraphic");
discardUnwind(0x531ba0, 0x47fa10, 0x47fb1d);
retire(0x47fa10, 0x47fb1d);
redirect(0x47fa10, "InitLabelWindow");

// Puzzle construction.
discardUnwind(0x5316d8, 0x473bf0, 0x473cee);
retire(0x473bf0, 0x473cee);
redirect(0x473bf0, "InitJigsawPanel");
discardUnwind(0x52ff68, 0x4168a0, 0x4169b1);
retire(0x4168a0, 0x4169b1);
redirect(0x4168a0, "InitBrickPanel");
discardUnwind(0x5318b8, 0x4791b0, 0x479320);
retire(0x4791b0, 0x479320);
redirect(0x4791b0, "InitLetterDial");
discardUnwind(0x530088, 0x41a130, 0x41a2ac);
retire(0x41a130, 0x41a2ac);
redirect(0x41a130, "InitGearPanel");
discardUnwind(0x52fe90, 0x4155b0, 0x41574e);
retire(0x4155b0, 0x41574e);
redirect(0x4155b0, "InitKeypadPuzzle");
discardUnwind(0x5303c0, 0x422aa0, 0x422c35);
retire(0x422aa0, 0x422c35);
redirect(0x422aa0, "InitPhonePuzzle");
discardUnwind(0x530fb0, 0x456d00, 0x456e55);
retire(0x456d00, 0x456e55);
redirect(0x456d00, "InitTextPuzzle");

// Board labels.
discardUnwind(0x530df0, 0x44bca0, 0x44be0e);
retire(0x44bca0, 0x44be0e);
redirect(0x44bca0, "InitDominoPanel");
discardUnwind(0x5322d8, 0x49ca20, 0x49cb9d);
retire(0x49ca20, 0x49cb9d);
redirect(0x49ca20, "InitTemplePanel");
discardUnwind(0x5320d0, 0x497461, 0x4975f1);
retire(0x497461, 0x4975f1);
redirect(0x497461, "InitPhrasePanel");
discardUnwind(0x5304b0, 0x427a52, 0x427bf5);
retire(0x427a52, 0x427bf5);
redirect(0x427a52, "InitTravelPanel");
discardUnwind(0x530f10, 0x454441, 0x454662);
retire(0x454441, 0x454662);
redirect(0x454441, "InitCluePanel");

// Circuit panel.
discardUnwind(0x531f18, 0x48eff0, 0x48f229);
retire(0x48eff0, 0x48f229);
redirect(0x48eff0, "InitAlphabetPanel");
discardUnwind(0x531758, 0x474720, 0x4749ac);
retire(0x474720, 0x4749ac);
redirect(0x474720, "InitCircuitPanel");
discardUnwind(0x531788, 0x4749ac, 0x474af8);
retire(0x4749ac, 0x474af8);
redirect(0x4749ac, "CloseCircuitPanel");
retire(0x475245, 0x4755b8);
redirect(0x475245, "StartCircuitPanel");
retire(0x4755b8, 0x475716);
redirect(0x4755b8, "RunCircuitPanel");
retire(0x475c2f, 0x475d73);
redirect(0x475c2f, "TickCircuitPanel");

// Archive reader.
discardUnwind(0x532350, 0x49e8e3, 0x49ea0e);
retire(0x49e8e3, 0x49ea0e);
redirect(0x49e8e3, "InitArchiveReader");
retire(0x49eacb, 0x49ef6d);
redirect(0x49eacb, "OpenGameArchive");
retire(0x50b411, 0x50b495);
redirect(0x50b411, "SetSceneTrackFlag");
retire(0x49f8cf, 0x49faa6);
redirect(0x49f8cf, "ReadArchiveMember");
retire(0x49fd90, 0x4a03eb);
retire(0x4a03eb, 0x4a0511);
retire(0x4a05a7, 0x4a06f9);
redirect(0x4a05a7, "CloseAllArchives");
retire(0x4a06f9, 0x4a0919);

// Canvas raster.
retire(0x4bbfec, 0x4bc1bc);
retire(0x48d1d0, 0x48d248);
redirect(0x48d1d0, "RunCanvasProgram");
retire(0x4a3d76, 0x4a3fe0);
redirect(0x4a3d76, "SelectCanvasRaster");
retire(0x4a3fe0, 0x4a4256);
redirect(0x4a3fe0, "BindCanvasSource");
retire(0x4a3c56, 0x4a3d76);
redirect(0x4a3c56, "ClearCanvasPixels");
retire(0x4a4afe, 0x4a4c0e);
redirect(0x4a4afe, "DrawPenPixel");
retire(0x4a4c0e, 0x4a4cfa);
redirect(0x4a4c0e, "DrawCanvasPixel");

// Canvas storage.
retire(0x4a1668, 0x4a1b32);
redirect(0x4a1668, "CreateOwnedCanvas");
retire(0x4a1b32, 0x4a1fbf);
redirect(0x4a1b32, "CreateBufferCanvas");
retire(0x4a1fbf, 0x4a23e9);
redirect(0x4a1fbf, "CreateRowCanvas");
discardUnwind(0x532400, 0x4a23e9, 0x4a2eb6);
retire(0x4a23e9, 0x4a2eb6);
redirect(0x4a23e9, "WrapDisplayCanvas");
retire(0x4a3a43, 0x4a3b7a);
redirect(0x4a3a43, "DestroyPixelCanvas");

// Bitmap labels.
retire(0x4b8f74, 0x4b92d3);
redirect(0x4b8f74, "DrawGlyph32");
retire(0x4b9bd3, 0x4b9f50);
redirect(0x4b9bd3, "DrawGlyph24");
retire(0x4baa35, 0x4bada9);
redirect(0x4baa35, "DrawGlyph16");
retire(0x4bb7f7, 0x4bbb59);
redirect(0x4bb7f7, "DrawGlyph15");

// Canvas lines.
retire(0x4a766d, 0x4a77dc);
redirect(0x4a766d, "CopyBitmapText");
retire(0x4a77dc, 0x4a79d7);
redirect(0x4a77dc, "CopyBitmapLabel");
retire(0x4aebe7, 0x4af110);
redirect(0x4aebe7, "CanvasLineTo");

// Canvas copy.
retire(0x4a7d7c, 0x4a820e);
redirect(0x4a7d7c, "BlitCanvas");
retire(0x4a820e, 0x4a8a40);
redirect(0x4a820e, "CopyCanvasRegion");
retire(0x4a7a36, 0x4a7d7c);
redirect(0x4a7a36, "ExtractCanvasRegion");
retire(0x4a4cfa, 0x4a5093);
redirect(0x4a4cfa, "DrawCanvasRectangle");

// Control events.
retire(0x4ea2b5, 0x4ea3c0);
redirect(0x4ea2b5, "MeasureStaticText");
retire(0x49b667, 0x49b7a4);
redirect(0x49b667, "TickCaptionButton");
retire(0x4d90ea, 0x4d91f7);
redirect(0x4d90ea, "ReleaseCheckbox");
discardUnwind(0x533060, 0x4d7800, 0x4d792a);
retire(0x4d7800, 0x4d792a);
redirect(0x4d7800, "InitCheckbox");
retire(0x491429, 0x49154c);
redirect(0x491429, "ListProfiles");
retire(0x419ae3, 0x419bee);
redirect(0x419ae3, "SnapPanelPiece");
retire(0x418600, 0x418716);
redirect(0x418600, "CheckBoardCode");

// Button input.
retire(0x4cc26d, 0x4cc456);
redirect(0x4cc26d, "ReleaseButton");
retire(0x4cc456, 0x4cc6a9);
redirect(0x4cc456, "PressButton");
retire(0x4cc6a9, 0x4cc8ab);
redirect(0x4cc6a9, "DoubleClickButton");
retire(0x4cc8d4, 0x4ccd04);
redirect(0x4cc8d4, "TrackButton");
retire(0x4cd91b, 0x4cda8f);
redirect(0x4cd91b, "RepeatButton");
retire(0x4d9232, 0x4d943e);
redirect(0x4d9232, "CheckboxKey");

// Saved profiles.
discardUnwind(0x5314d8, 0x46d402, 0x46d523);
retire(0x46d402, 0x46d523);
redirect(0x46d402, "PickSavedProfile");
retire(0x46d523, 0x46d877);
redirect(0x46d523, "RemoveSavedProfile");
retire(0x46db4c, 0x46ddab);
redirect(0x46db4c, "SavedProfileEvent");
retire(0x46c047, 0x46c213);
redirect(0x46c047, "ShowSavedDetails");

// Load profile.
retire(0x46d877, 0x46da28);
redirect(0x46d877, "SetupSavedProfiles");
retire(0x46de6b, 0x46e12c);
redirect(0x46de6b, "LoadSavedProfile");
retire(0x46e156, 0x46e370);
redirect(0x46e156, "InspectSavedProfile");

// Save list.
retire(0x491286, 0x491429);
redirect(0x491286, "EnumerateSavedGames");
retire(0x46c309, 0x46c666);
redirect(0x46c309, "AppendSavedGame");
retire(0x46c666, 0x46ca0b);
redirect(0x46c666, "PopulateSavedGames");

// Magnetic key.
retire(0x46e548, 0x46e746);
redirect(0x46e548, "DrawMagneticPattern");
retire(0x46e8c3, 0x46ea29);
redirect(0x46e8c3, "OpenMagneticKey");
retire(0x46eb86, 0x46ede6);
redirect(0x46eb86, "TickMagneticKey");

// Delete save.
retire(0x46beac, 0x46c047);
redirect(0x46beac, "DeleteSelectedSave");

// Flic frames.
retire(0x48c65d, 0x48c779);
redirect(0x48c65d, "CopyFlicPixels");
retire(0x48c779, 0x48c9f0);
redirect(0x48c779, "DecodeFlicFrame");
retire(0x48c9f0, 0x48cb06);
redirect(0x48c9f0, "DecodeFlicPalette");
retire(0x48cb41, 0x48cdae);
redirect(0x48cb41, "NextFlicFrame");
retire(0x48cdae, 0x48d005);
redirect(0x48cdae, "NextFlicPalette");
retire(0x48d005, 0x48d117);
redirect(0x48d005, "SeekFlicFrame");
retire(0x48dab4, 0x48dbbd);
redirect(0x48dab4, "LoadSequenceView");

// Flic storage.
discardUnwind(0x531dc0, 0x485b50, 0x486029);
retire(0x485b50, 0x486029);
redirect(0x485b50, "OpenFlicFile");
discardUnwind(0x531df0, 0x486029, 0x486633);
retire(0x486029, 0x486633);
redirect(0x486029, "OpenFlicMember");
discardUnwind(0x531e20, 0x486633, 0x486a80);
retire(0x486633, 0x486a80);
redirect(0x486633, "OpenFlicMemory");
retire(0x486a80, 0x486beb);
redirect(0x486a80, "CloseFlic");

// Canvas overlay.
discardUnwind(0x532e00, 0x4c810d, 0x4c8202);
retire(0x4c810d, 0x4c8202);
redirect(0x4c810d, "CaptureTgaScreen");
retire(0x48235a, 0x48247b);
redirect(0x48235a, "ClearPanelOverlay");
retire(0x444c5d, 0x444d59);
redirect(0x444c5d, "RestoreCanvasArea");

// Action icons.
retire(0x48213f, 0x48227e);
redirect(0x48213f, "CloseActionIcons");
discardUnwind(0x531c90, 0x48247b, 0x482782);
retire(0x48247b, 0x482782);
redirect(0x48247b, "TickActionIcons");
retire(0x48287a, 0x482a5b);
redirect(0x48287a, "PaintActionIcons");

// Action grid.
discardUnwind(0x531c18, 0x48054e, 0x480705);
retire(0x48054e, 0x480705);
redirect(0x48054e, "InitActionGrid");
discardUnwind(0x531c68, 0x481e3e, 0x48213f);
retire(0x481e3e, 0x48213f);
redirect(0x481e3e, "OpenActionGrid");
discardUnwind(0x531bf0, 0x480290, 0x480522);
retire(0x480290, 0x480522);
redirect(0x480290, "SelectRoomAction");

// Strip buttons.
discardUnwind(0x531ce8, 0x483b8f, 0x483e05);
retire(0x483b8f, 0x483e05);
redirect(0x483b8f, "InitStripButton");
retire(0x483f7e, 0x4840ba);
redirect(0x483f7e, "DrawStripButton");
retire(0x4840ba, 0x484432);
redirect(0x4840ba, "ShowStripButton");
retire(0x484432, 0x484668);
redirect(0x484432, "RenderStripButton");

// Scene progress.
retire(0x484f0f, 0x4850c4);
redirect(0x484f0f, "TrimPlayerName");
discardUnwind(0x531d70, 0x4850c4, 0x485272);
retire(0x4850c4, 0x485272);
redirect(0x4850c4, "InitSceneProgress");
retire(0x485392, 0x4855a0);
redirect(0x485392, "ShowSceneProgress");
retire(0x485636, 0x485957);
redirect(0x485636, "AdvanceSceneGauge");

// New player.
discardUnwind(0x531a98, 0x47b8a8, 0x47ba28);
retire(0x47b8a8, 0x47ba28);
redirect(0x47b8a8, "StartPlayerProfile");
retire(0x47ba28, 0x47bd28);
redirect(0x47ba28, "DeletePlayerProfile");
retire(0x47bd28, 0x47be2c);
redirect(0x47bd28, "SetupPlayerList");

// Puzzle keypads.
retire(0x47a80a, 0x47aab8);
redirect(0x47a80a, "PressPinKey");
retire(0x479ca9, 0x479eba);
redirect(0x479ca9, "PressLetterKey");
retire(0x47aab8, 0x47aeae);
redirect(0x47aab8, "ClickPinKey");

// Navigation panel.
retire(0x478b37, 0x478cdd);
redirect(0x478b37, "ChooseCodeDigit");
retire(0x47e505, 0x47e636);
redirect(0x47e505, "BeginNavigationDrag");
retire(0x47e046, 0x47e2bc);
redirect(0x47e046, "HoverNavigation");
discardUnwind(0x531b38, 0x47d42a, 0x47d75f);
retire(0x47d42a, 0x47d75f);
redirect(0x47d42a, "InitNavigationPanel");
retire(0x47d85c, 0x47da2b);
redirect(0x47d85c, "PositionNavigationPanel");
retire(0x47da2b, 0x47dd75);
redirect(0x47da2b, "ClickNavigationPanel");

// Video chapters.
discardUnwind(0x531628, 0x470cf0, 0x470ef9);
retire(0x470cf0, 0x470ef9);
redirect(0x470cf0, "InitVideoPuzzle");
discardUnwind(0x531650, 0x470ef9, 0x471015);
retire(0x470ef9, 0x471015);
redirect(0x470ef9, "CloseVideoPuzzle");
retire(0x471765, 0x47189c);
redirect(0x471765, "ChooseVideoChapter");
retire(0x47195d, 0x471aa7);
redirect(0x47195d, "ListVideoChapters");

// Choice panel.
retire(0x477c9d, 0x477e1f);
redirect(0x477c9d, "PlaceChoicePanel");
retire(0x477e1f, 0x478006);
redirect(0x477e1f, "ClickChoicePanel");
retire(0x473a72, 0x473bd5);
redirect(0x473a72, "RenderOverlaySprite");

// Choice notes.
discardUnwind(0x531818, 0x476c05, 0x476dc8);
retire(0x476c05, 0x476dc8);
redirect(0x476c05, "CloseChoicePanel");
retire(0x476f41, 0x4772c6);
redirect(0x476f41, "LoadChoiceNotes");
retire(0x47c849, 0x47c9b4);
redirect(0x47c849, "PreferencesDialogKey");

// Choice animation.
discardUnwind(0x5317d8, 0x476850, 0x476c05);
retire(0x476850, 0x476c05);
redirect(0x476850, "InitChoicePanel");
retire(0x477726, 0x477ba9);
redirect(0x477726, "OpenChoicePanel");

// Binding events.
retire(0x459c3c, 0x459d51);
redirect(0x459c3c, "BindingDialogKey");
retire(0x459d51, 0x459e72);
redirect(0x459d51, "BindingCommand");
retire(0x459e72, 0x459fe3);
redirect(0x459e72, "ChangeBinding");
retire(0x45a571, 0x45a682);
redirect(0x45a571, "ResetBindings");

// Binding layout.
discardUnwind(0x531028, 0x4594e0, 0x459697);
retire(0x4594e0, 0x459697);
redirect(0x4594e0, "InitBindingDialog");
retire(0x45999b, 0x459aeb);
redirect(0x45999b, "PopulateBindings");
retire(0x459fe3, 0x45a17a);
redirect(0x459fe3, "PickBinding");

// Dialog focus.
retire(0x402939, 0x402a4e);
redirect(0x402939, "ImageMenuKey");
retire(0x40c91b, 0x40ca86);
redirect(0x40c91b, "SliderMenuKey");
retire(0x4418a3, 0x4419e8);
redirect(0x4418a3, "SequenceDialogKey");
retire(0x499c0a, 0x499d51);
redirect(0x499c0a, "SoundMenuKey");

// Sound dialog.
discardUnwind(0x532178, 0x499246, 0x499407);
retire(0x499246, 0x499407);
redirect(0x499246, "CloseSoundDialog");
discardUnwind(0x5321a0, 0x499407, 0x499b7d);
retire(0x499407, 0x499b7d);
redirect(0x499407, "CreateSoundControls");
retire(0x499d51, 0x49a142);
redirect(0x499d51, "SoundControlCommand");
retire(0x49a182, 0x49a616);
redirect(0x49a182, "PaintSoundDialog");
retire(0x49a616, 0x49a87a);
redirect(0x49a616, "ResetSoundControls");

retire(0x414db2, 0x414dd1); // obsolete device record accessor

// Score startup.
retire(0x414ac0, 0x414cfd);
redirect(0x414ac0, "InitializeScore");

retire(0x49e3fe, 0x49e41e); // direct score loading
retire(0x49e278, 0x49e299); // trigger installed with score

// Room score.
retire(0x414e73, 0x4150b5);
redirect(0x414e73, "LoadRoomScore");
retire(0x4147f1, 0x41491e);
redirect(0x4147f1, "SelectDirectoryEntry");

// Sequence input.
retire(0x4159c8, 0x415afa);
redirect(0x4159c8, "ClickSequenceKey");
retire(0x415bb1, 0x415d09);
redirect(0x415bb1, "KeepSequencePrefix");
discardUnwind(0x52ff10, 0x415d50, 0x415f11);
retire(0x415d50, 0x415f11);
redirect(0x415d50, "InitConfigurationDialog");

retire(0x4132cc, 0x4134ea); // Steam movement loop superseded by BrainMove

// Brain events.
retire(0x4113a7, 0x4114a6);
redirect(0x4113a7, "PaintBrainIndicator");
retire(0x4114a6, 0x4116dc);
redirect(0x4114a6, "PaintBrainMeter");
retire(0x41384d, 0x413985);
redirect(0x41384d, "AddBrainActor");
retire(0x4139ed, 0x413ae6);
redirect(0x4139ed, "BrainPointer");
retire(0x413b1e, 0x413ef6);
redirect(0x413b1e, "BrainTimer");

// Brain board.
retire(0x4125fc, 0x412be1);
redirect(0x4125fc, "StartBrainPuzzle");
retire(0x412f5e, 0x413135);
redirect(0x412f5e, "AdvanceBrainActor");

// Pattern layout.
retire(0x4410fa, 0x441351);
redirect(0x4410fa, "LabelPatternButton");
retire(0x441351, 0x4414d0);
redirect(0x441351, "StartPatternDialog");
discardUnwind(0x5309e8, 0x4414d0, 0x441688);
retire(0x4414d0, 0x441688);
redirect(0x4414d0, "ReadPatternFrames");

// Pattern labels.
retire(0x440d3b, 0x440ecf);
redirect(0x440d3b, "DrawPatternLabel");
retire(0x440ecf, 0x4410c4);
redirect(0x440ecf, "DrawSmoothPatternLabel");
retire(0x4419e8, 0x441bf8);
redirect(0x4419e8, "PatternShortcut");
retire(0x441fd9, 0x442199);
redirect(0x441fd9, "RestorePatternDialog");

// Panel commands.
retire(0x40895c, 0x408abe);
redirect(0x40895c, "PanelNewGame");
retire(0x408abe, 0x408cb7);
redirect(0x408abe, "PanelLoadGame");
retire(0x408cb7, 0x408df3);
redirect(0x408cb7, "PanelSaveGame");
retire(0x408df3, 0x408f57);
redirect(0x408df3, "PanelConfigure");
retire(0x40900e, 0x40921f);
redirect(0x40900e, "PanelQuit");

// Panel movies.
retire(0x407b66, 0x407d73);
redirect(0x407b66, "ChoosePanelCommand");
retire(0x407fa5, 0x408291);
redirect(0x407fa5, "PlayPanelOpening");
retire(0x408291, 0x40857d);
redirect(0x408291, "PlayPanelClosing");

// Folding pane.
retire(0x405fe8, 0x406260);
redirect(0x405fe8, "FoldPane");
retire(0x4070c3, 0x407210);
redirect(0x4070c3, "StartPanePreview");
retire(0x407210, 0x40739d);
redirect(0x407210, "StopPanePreview");
retire(0x40857d, 0x408871);
redirect(0x40857d, "HoverCommandPane");

// Side hover.
retire(0x43b4e4, 0x43ba5f);
redirect(0x43b4e4, "HoverTravelPane");
retire(0x43da71, 0x43dfc1);
redirect(0x43da71, "HoverInventoryPane");

// Dock layout.
discardUnwind(0x52fbf0, 0x403f80, 0x404260);
retire(0x403f80, 0x404260);
redirect(0x403f80, "InitDockPane");
retire(0x404306, 0x40484b);
redirect(0x404306, "LayoutDockPane");
retire(0x406260, 0x4063db);
redirect(0x406260, "SetPaneDocking");

// Clue display.
retire(0x40de9d, 0x40dfa5);
redirect(0x40de9d, "RefreshClues");
retire(0x40dfa5, 0x40e163);
redirect(0x40dfa5, "DrawClueScore");
retire(0x40e994, 0x40ebef);
redirect(0x40e994, "ListClues");

// Slide open.
retire(0x404975, 0x405179);
redirect(0x404975, "SlidePaneOpen");

// Dock paint.
retire(0x406656, 0x406fc2);
redirect(0x406656, "RepaintDockPane");

// Top panel.
discardUnwind(0x52fc40, 0x407600, 0x407a07);
retire(0x407600, 0x407a07);
redirect(0x407600, "InitTopPanel");

// Travel view.
retire(0x4275e2, 0x4276f4);
redirect(0x4275e2, "RefreshTravelView");
retire(0x4277f7, 0x4278e2);
redirect(0x4277f7, "CheckTravelMedia");
retire(0x42812c, 0x428225);
redirect(0x42812c, "MarkTravelTab");

// Help resources.
retire(0x4d98e8, 0x4d9a84);
redirect(0x4d98e8, "LookupGameString");
discardUnwind(0x532d98, 0x4c59e7, 0x4c5b11);
retire(0x4c59e7, 0x4c5b11);
redirect(0x4c59e7, "OpenDialogHelp");
discardUnwind(0x530370, 0x420768, 0x42088d);
retire(0x420768, 0x42088d);
redirect(0x420768, "InitHelpList");

// History view.
retire(0x41fce0, 0x41fe4f);
redirect(0x41fce0, "FillHelpHistory");
retire(0x41feb7, 0x41ffe6);
redirect(0x41feb7, "HandleHelpHistory");
retire(0x42efa0, 0x42f0c3);
redirect(0x42efa0, "CaptureSceneBackdrop");

// Canvas clipping.
retire(0x4906c9, 0x490800);
redirect(0x4906c9, "ClearCaptionCanvas");
retire(0x4d4fc9, 0x4d50ca);
redirect(0x4d4fc9, "ApplyCursorClip");

// Script captions.
discardUnwind(0x530e90, 0x451029, 0x45122f);
retire(0x451029, 0x45122f);
redirect(0x451029, "InitCaptionList");
retire(0x4512cd, 0x451423);
redirect(0x4512cd, "AppendScriptCaption");
discardUnwind(0x530ee8, 0x451423, 0x4515fb);
retire(0x451423, 0x4515fb);
redirect(0x451423, "PlayScriptCaptions");

// Media lookups.
retire(0x443137, 0x443253);
redirect(0x443137, "LookupMovieFooter");
retire(0x45ba54, 0x45bb54);
redirect(0x45ba54, "ResolveMovieVolume");
discardUnwind(0x531078, 0x45b545, 0x45b93f);
redirect(0x45ac82, "LocalExaminationPath");
redirect(0x45bb54, "LocalDataPath");

// Board selections.
retire(0x49814a, 0x49827f);
redirect(0x49814a, "SelectGridLetter");
retire(0x434700, 0x434812);
redirect(0x434700, "PickUpBoardTile");
retire(0x49cfb1, 0x49d0f2);
redirect(0x49cfb1, "MatchGridTarget");
retire(0x4672da, 0x467400);
redirect(0x4672da, "ReleaseLargeSlots");

// Camera motion.
retire(0x50d705, 0x50d835);
redirect(0x50d705, "PitchCamera");
retire(0x50e5a7, 0x50e717);
redirect(0x50e5a7, "PrepareProjection");
retire(0x51050a, 0x510606);
redirect(0x51050a, "LimitCornerMotion");
retire(0x51661a, 0x5167f2);
redirect(0x51661a, "NormalizeCameraBasis");

// Camera planes.
retire(0x50d586, 0x50d705);
redirect(0x50d586, "YawCamera");
retire(0x50da37, 0x50dc11);
redirect(0x50da37, "SetProjectionPlanes");
retire(0x50dc11, 0x50dd6a);
redirect(0x50dc11, "UpdateFrustum");

// Project and slide.
retire(0x50fd98, 0x50fef7);
retire(0x510606, 0x510781);
redirect(0x510606, "SolveWallContact");

// Sweep motion.
retire(0x5102e0, 0x51050a);
redirect(0x5102e0, "NextCollisionEdge");
retire(0x51086f, 0x510fc1);
redirect(0x51086f, "SweepMotion");

// Height path.
retire(0x5111e6, 0x5113d7);
redirect(0x5111e6, "TrackFloorHeight");
retire(0x5113d7, 0x5115f3);
redirect(0x5113d7, "MoveAcrossSteps");

// Visible faces.
retire(0x514957, 0x514adc);
redirect(0x514957, "VisitVisibleFaces");
retire(0x529e00, 0x529f51);

// Polygon clipping.
discardUnwind(0x533928, 0x50dd6a, 0x50e09a);
retire(0x50dd6a, 0x50e09a);
redirect(0x50dd6a, "InitViewVolume");
retire(0x50ea22, 0x50f4d0);
redirect(0x50ea22, "ClipViewPolygon");

// Horizontal scroll.
discardUnwind(0x533418, 0x4ea440, 0x4ea5b1);
retire(0x4ea440, 0x4ea5b1);
redirect(0x4ea440, "InitHorizontalScroll");
retire(0x4eb19f, 0x4eb3bd);
redirect(0x4eb19f, "PressHorizontalScroll");
retire(0x4eb3bd, 0x4eb694);
redirect(0x4eb3bd, "ReleaseHorizontalScroll");

// Windows dispatches input and window timers directly.
retire(0x4c6de6, 0x4c6e4f);
redirect(0x4c6de6, "DispatchFilteredInput");
retire(0x4c7f13, 0x4c7f95);
retire(0x4eda08, 0x4eda63);
retire(0x4edb69, 0x4edcf9);
redirect(0x4edb69, "CancelWindowClock");
retire(0x4ede10, 0x4ee2c6);

// Scroll paint.
retire(0x4eb694, 0x4ebd12);
redirect(0x4eb694, "PaintHorizontalScroll");
retire(0x4ec9e1, 0x4eccfa);
redirect(0x4ec9e1, "RepeatHorizontalScroll");
discardUnwind(0x533468, 0x4ecd4e, 0x4ecf55);
retire(0x4ecd4e, 0x4ecf55);
redirect(0x4ecd4e, "LoadHorizontalThumb");

// Message dialog.
discardUnwind(0x532c38, 0x4c1fb0, 0x4c21e5);
retire(0x4c1fb0, 0x4c21e5);
redirect(0x4c1fb0, "InitGameDialog");
discardUnwind(0x533350, 0x4e6060, 0x4e61f8);
retire(0x4e6060, 0x4e61f8);
redirect(0x4e6060, "InitGameMessage");
retire(0x4e62fb, 0x4e664b);
redirect(0x4e62fb, "LayoutGameMessage");

// List control.
discardUnwind(0x5332f8, 0x4e25b0, 0x4e28da);
retire(0x4e25b0, 0x4e28da);
redirect(0x4e25b0, "InitListControl");
retire(0x4e434b, 0x4e449e);
redirect(0x4e434b, "ReleaseListControl");
retire(0x4e551d, 0x4e5756);
redirect(0x4e551d, "ResetListControl");
retire(0x4e5b77, 0x4e5dcd);
redirect(0x4e5b77, "ScrollListTimer");

// List rows.
retire(0x4e4a26, 0x4e4e3b);
redirect(0x4e4a26, "AddListRow");

// List input.
retire(0x4e3c4d, 0x4e3f09);
redirect(0x4e3c4d, "DragListSelection");
retire(0x4e3f5f, 0x4e434b);
redirect(0x4e3f5f, "PressListControl");

// List paint.
retire(0x4e2dee, 0x4e34fe);
redirect(0x4e2dee, "PaintListRow");
retire(0x4e34fe, 0x4e3ab2);
redirect(0x4e34fe, "UpdateListRows");

// Vertical scroll.
discardUnwind(0x5331d0, 0x4dc110, 0x4dc34f);
retire(0x4dc110, 0x4dc34f);
redirect(0x4dc110, "InitVerticalScroll");
retire(0x4dc789, 0x4dcac6);
redirect(0x4dc789, "HitVerticalScroll");
retire(0x4dcac6, 0x4dd094);
redirect(0x4dcac6, "DragVerticalScroll");
retire(0x4dd094, 0x4dd242);
redirect(0x4dd094, "PressVerticalScroll");
retire(0x4dd242, 0x4dd4cd);
redirect(0x4dd242, "ReleaseVerticalScroll");
retire(0x4def32, 0x4df1ff);
redirect(0x4def32, "RepeatVerticalScroll");

// Vertical art.
retire(0x4dd9ad, 0x4ddc2b);
redirect(0x4dd9ad, "PaintVerticalTrack");
retire(0x4de4ec, 0x4dee01);
redirect(0x4de4ec, "PaintDownArrow");
discardUnwind(0x533220, 0x4df253, 0x4df464);
retire(0x4df253, 0x4df464);
redirect(0x4df253, "LoadVerticalThumb");

// Picture files.
discardUnwind(0x533138, 0x4daa7b, 0x4dac7b);
retire(0x4daa7b, 0x4dac7b);
redirect(0x4daa7b, "InitFilePicture");
discardUnwind(0x533160, 0x4dac7b, 0x4dae81);
retire(0x4dac7b, 0x4dae81);
redirect(0x4dac7b, "InitArchivePicture");
retire(0x4db1ad, 0x4db303);
redirect(0x4db1ad, "ReadTgaFile");
discardUnwind(0x533188, 0x4db52e, 0x4db903);
retire(0x4db52e, 0x4db903);
redirect(0x4db52e, "CreatePictureCanvas");
retire(0x4db903, 0x4dbb56);
redirect(0x4db903, "BuildTgaCanvas");
retire(0x4dbc46, 0x4dbfec);
redirect(0x4dbc46, "SaveTgaFile");
retire(0x4dbfec, 0x4dc110);
redirect(0x4dbfec, "BuildGifCanvas");

// Font cache.
retire(0x4d96e9, 0x4d984e);
redirect(0x4d96e9, "CloseResourceCache");
discardUnwind(0x5330b0, 0x4d9af6, 0x4d9f95);
retire(0x4d9af6, 0x4d9f95);
redirect(0x4d9af6, "FindBitmapFont");
discardUnwind(0x5330e8, 0x4d9f95, 0x4da235);
retire(0x4d9f95, 0x4da235);
redirect(0x4d9f95, "FindSmoothFont");
discardUnwind(0x533110, 0x4da235, 0x4da4b2);
retire(0x4da235, 0x4da4b2);
redirect(0x4da235, "ReadSmoothFont");

// Radio input.
discardUnwind(0x533010, 0x4d5fd0, 0x4d6134);
retire(0x4d5fd0, 0x4d6134);
redirect(0x4d5fd0, "InitRadio");
retire(0x4d730b, 0x4d74f0);
redirect(0x4d730b, "ReleaseRadio");
retire(0x4d757f, 0x4d7742);
redirect(0x4d757f, "RadioKey");

// Checkbox paint.
retire(0x4d7a36, 0x4d8f7d);
redirect(0x4d7a36, "PaintCheckbox");

// Canvas gradient.
retire(0x4a5dba, 0x4a7272);
redirect(0x4a5dba, "FillCanvasGradient");

// Dropdown.
discardUnwind(0x533248, 0x4df860, 0x4dfd20);
retire(0x4df860, 0x4dfd20);
redirect(0x4df860, "InitDropdown");
retire(0x4dfdc9, 0x4dffc7);
redirect(0x4dfdc9, "PaintDropdown");
retire(0x4dffc7, 0x4e0569);
redirect(0x4dffc7, "PaintDropdownButton");
discardUnwind(0x5332d0, 0x4e1f9f, 0x4e22dc);
retire(0x4e1f9f, 0x4e22dc);
redirect(0x4e1f9f, "InitPictureStrip");

// Label paint.
retire(0x4e9b89, 0x4ea0ed);
redirect(0x4e9b89, "PaintStaticLabel");
retire(0x4ed07c, 0x4ed84c);
redirect(0x4ed07c, "PaintGroupFrame");

// Pointer view.
retire(0x4ac963, 0x4acc02);
redirect(0x4ac963, "CloneCanvasView");
discardUnwind(0x532f80, 0x4d0330, 0x4d04dc);
retire(0x4d0330, 0x4d04dc);
redirect(0x4d0330, "InitPointerView");
discardUnwind(0x532fa8, 0x4d04dc, 0x4d0656);
retire(0x4d04dc, 0x4d0656);
redirect(0x4d04dc, "ClosePointerView");
discardUnwind(0x532fd0, 0x4d0656, 0x4d0ab6);
retire(0x4d0656, 0x4d0ab6);
redirect(0x4d0656, "SelectPointerStyle");
retire(0x4d5dc0, 0x4d5fcc);
redirect(0x4d5dc0, "DrawPointerFrame");

// Pointer hide.
retire(0x4d2039, 0x4d294c);
redirect(0x4d2039, "UseSystemPointer");
retire(0x4d4373, 0x4d4c3a);
redirect(0x4d4373, "HidePointerView");

// Dialog loop.
discardUnwind(0x532cb0, 0x4c33d8, 0x4c36a4);
retire(0x4c33d8, 0x4c36a4);
redirect(0x4c33d8, "RunModalDialog");
discardUnwind(0x532cd8, 0x4c36a4, 0x4c3954);
retire(0x4c36a4, 0x4c3954);
redirect(0x4c36a4, "RunModelessDialog");
retire(0x4c4a59, 0x4c4cb4);
redirect(0x4c4a59, "MoveDialogOutline");
retire(0x4c4cd4, 0x4c4eb6);
redirect(0x4c4cd4, "BeginDialogDrag");

// Window service.
discardUnwind(0x532dc0, 0x4c6170, 0x4c6b8a);
retire(0x4c6170, 0x4c6b8a);
redirect(0x4c6170, "InitWindowService");
retire(0x4c6b8a, 0x4c6ce6);
redirect(0x4c6b8a, "CloseWindowService");
retire(0x4c76b4, 0x4c7a2b);
redirect(0x4c76b4, "BeginWindowPaint");
retire(0x4c7a71, 0x4c7dd5);
redirect(0x4c7a71, "StartWindowPaint");

// Entry control.
discardUnwind(0x532f30, 0x4ce280, 0x4ce484);
retire(0x4ce280, 0x4ce484);
redirect(0x4ce280, "CreateEntryField");
retire(0x4ce5e1, 0x4cee61);
redirect(0x4ce5e1, "PaintEntryField");
retire(0x4cef67, 0x4cf0f9);
redirect(0x4cef67, "DragEntrySelection");
retire(0x4cf0f9, 0x4cf367);
redirect(0x4cf0f9, "InsertEntryCharacter");
retire(0x4cf367, 0x4cf88b);
redirect(0x4cf367, "HandleEntryKey");
retire(0x4cfe46, 0x4d0031);
redirect(0x4cfe46, "DrawEntryCaret");

// Button artwork.
discardUnwind(0x532f08, 0x4cdae3, 0x4cdc6e);
retire(0x4cdae3, 0x4cdc6e);
redirect(0x4cdae3, "LoadButtonArtwork");
retire(0x4cdc6e, 0x4cdecc);
redirect(0x4cdc6e, "PrintButtonCaption");

// Button animation.
retire(0x4cae03, 0x4caf8d);
redirect(0x4cae03, "DrawPressButton");
retire(0x4caf8d, 0x4cb2a0);
redirect(0x4caf8d, "AnimateButtonFrames");

// Panel artwork.
discardUnwind(0x532c08, 0x4c1ace, 0x4c1e8a);
retire(0x4c1ace, 0x4c1e8a);
redirect(0x4c1ace, "ReadPanelArtwork");
discardUnwind(0x530d30, 0x448b10, 0x448ec4);
retire(0x448b10, 0x448ec4);
redirect(0x448b10, "LoadGifArtwork");
retire(0x4a92cd, 0x4a9c4b);
redirect(0x4a92cd, "StretchCanvasRegion");

// Dialog resources.
discardUnwind(0x532c88, 0x4c2d8a, 0x4c33d8);
retire(0x4c2d8a, 0x4c33d8);
redirect(0x4c2d8a, "CreateFormWindow");
discardUnwind(0x532d00, 0x4c3954, 0x4c4845);
retire(0x4c3954, 0x4c4845);
redirect(0x4c3954, "CreateDialogControl");
retire(0x4c5c26, 0x4c60c4);
redirect(0x4c5c26, "ParseControlTitle");
discardUnwind(0x532e28, 0x4c8660, 0x4c8915);
retire(0x4c8660, 0x4c8915);
redirect(0x4c8660, "InitDialogButton");
retire(0x4ad976, 0x4ae0d0);

retire(0x4c4f70, 0x4c5522);
redirect(0x4c4f70, "DismissDialogOutline");

retire(0x4ccf59, 0x4cd515);
redirect(0x4ccf59, "ShowButtonTip");
retire(0x4cd515, 0x4cd5be);
redirect(0x4cd515, "HideButtonTip");

retire(0x4b5989, 0x4b6861);
redirect(0x4b5989, "DrawAntialiasedText");
retire(0x4c23ed, 0x4c2d8a);
redirect(0x4c23ed, "PaintDialogPanel");

discardUnwind(0x532eb8, 0x4ca042, 0x4cab88);
retire(0x4ca042, 0x4cab88);
redirect(0x4ca042, "BuildPressedArtwork");
retire(0x4cb2a0, 0x4cc0bf);
redirect(0x4cb2a0, "PaintStandardButton");

retire(0x46cacc, 0x46d15c);
redirect(0x46cacc, "PaintSaveColumns");
retire(0x42098f, 0x421062);
redirect(0x42098f, "PaintHelpRow");
retire(0x44a44e, 0x44af6f);
redirect(0x44a44e, "PaintDocumentPreview");
retire(0x41acd3, 0x41b252);
redirect(0x41acd3, "InitializeGearPanel");

retire(0x487233, 0x487ae3);
retire(0x48866c, 0x488fbe);
retire(0x488fbe, 0x48a15e);

discardUnwind(0x5308b8, 0x43c8d0, 0x43d1dc);
retire(0x43c8d0, 0x43d1dc);
redirect(0x43c8d0, "InitInventoryPane");
retire(0x468733, 0x468df4);
redirect(0x468733, "AnimateInventorySlot");

discardUnwind(0x530a60, 0x443980, 0x443fa0);
retire(0x443980, 0x443fa0);
redirect(0x443980, "InitConfigurationMenu");
discardUnwind(0x530dc0, 0x4492e7, 0x449a37);
retire(0x4492e7, 0x449a37);
redirect(0x4492e7, "BeginItemExamination");

// The private file browser lost its only factories at 444d60 and 444e32.
// Its dialog table, initializer, command handler and scanner form a closed set.
retire(0x52ba98, 0x52bb78);
retire(0x444f20, 0x445364);
retire(0x445364, 0x445b4f);
retire(0x445b4f, 0x446013);

retire(0x4c55d6, 0x4c59e7);
redirect(0x4c55d6, "PaintDialogInterior");
retire(0x4c128f, 0x4c1657);
redirect(0x4c128f, "RepaintWindowArea");
retire(0x4bf0c2, 0x4bf31f);
redirect(0x4bf0c2, "HideGameWindow");
retire(0x4bee5b, 0x4befb9);
redirect(0x4bee5b, "CloseGameWindow");
retire(0x4bf3ea, 0x4bf6b7);
redirect(0x4bf3ea, "GameWindowCharacter");
retire(0x4cc0bf, 0x4cc26d);
redirect(0x4cc0bf, "DrawButtonFocus");
discardUnwind(0x532ee0, 0x4cabb8, 0x4cae03);
retire(0x4cabb8, 0x4cae03);
redirect(0x4cabb8, "LoadPictureFrame");
retire(0x4313a0, 0x431810);
redirect(0x4313a0, "PaintPuzzlePiece");

retire(0x4679e3, 0x467e1e);
redirect(0x4679e3, "PaintInventorySlot");
retire(0x46841b, 0x4685c8);
redirect(0x46841b, "RefreshInventorySlots");
retire(0x43ef59, 0x43f103);
redirect(0x43ef59, "RestoreInventorySlider");
retire(0x43f61d, 0x43fa36);
redirect(0x43f61d, "PaintInventoryHeader");
discardUnwind(0x530938, 0x43f34f, 0x43f525);
retire(0x43f34f, 0x43f525);
redirect(0x43f34f, "InventoryHintTimer");
retire(0x449f3a, 0x44a2ca);
redirect(0x449f3a, "PaintExaminationMatte");
retire(0x42ea1e, 0x42ec07);
redirect(0x42ea1e, "PaintResponsePanel");
retire(0x42ecd8, 0x42ee79);
redirect(0x42ecd8, "SelectResponseRow");
retire(0x42dfef, 0x42e5d1); // private helper of PaintResponsePanel

retire(0x492f03, 0x49324b);
redirect(0x492f03, "PaintPuzzleScore");
retire(0x49324b, 0x4935be);
redirect(0x49324b, "PaintPuzzleMeter");
retire(0x493efe, 0x494077);
redirect(0x493efe, "PaintPuzzleCaption");
retire(0x4940ca, 0x494611);
redirect(0x4940ca, "ShowPuzzleNotice");
retire(0x496049, 0x4961c2);
redirect(0x496049, "PaintPuzzleLabels");

retire(0x4236e9, 0x4238f4);
redirect(0x4236e9, "PaintOwnerCaption");
retire(0x456a90, 0x456cb8);
redirect(0x456a90, "PaintNameLabel");
retire(0x471d5c, 0x472265);
redirect(0x471d5c, "PaintFramedListRow");
retire(0x48ede6, 0x48efed);
redirect(0x48ede6, "PaintAlphabetRow");
retire(0x49c025, 0x49c4d9);
redirect(0x49c025, "PaintListEvent");

retire(0x4311c6, 0x4313a0);
redirect(0x4311c6, "MoveBoardPiece");
retire(0x434f3e, 0x435187);
redirect(0x434f3e, "TurnBoardPiece");
retire(0x435187, 0x43547d);
redirect(0x435187, "OrientBoardPiece");
retire(0x433f5e, 0x43415d);
redirect(0x433f5e, "PaintPieceBoard");
retire(0x434ad0, 0x434c19);
redirect(0x434ad0, "RefreshBoardPiece");

retire(0x475dab, 0x476123);
redirect(0x475dab, "PickUpLayeredTile");

retire(0x4564e5, 0x4567ce);
redirect(0x4564e5, "NamePanelTimer");

retire(0x40b0a8, 0x40b214);
redirect(0x40b0a8, "LoadTurnLabels");
retire(0x40bc52, 0x40be1a);
redirect(0x40bc52, "ReplayBoardMove");
retire(0x417365, 0x4174b0);
redirect(0x417365, "DropDomino");
retire(0x417944, 0x417a97);
redirect(0x417944, "CheckDominoRow");
retire(0x419239, 0x41939f);
redirect(0x419239, "EditWordPanel");
retire(0x419bee, 0x419d6f);
redirect(0x419bee, "SnapMagneticPiece");
retire(0x422f89, 0x423119);
redirect(0x422f89, "UpdateGreenPrompt");
retire(0x433a18, 0x433b55);
redirect(0x433a18, "PressPieceBoard");
retire(0x49267d, 0x492806);
redirect(0x49267d, "SweepRailTargets");
retire(0x492c40, 0x492dde);
redirect(0x492c40, "SpawnRailTarget");
retire(0x496384, 0x4964ce);
redirect(0x496384, "FireRailShot");
retire(0x4989f0, 0x498b9a);
redirect(0x4989f0, "LetterGridKey");

retire(0x41da15, 0x41db76);
redirect(0x41da15, "PanFromPointer");
retire(0x41dc7c, 0x41ddbe);
redirect(0x41dc7c, "DropSceneItem");
retire(0x41e239, 0x41e41d);
redirect(0x41e239, "SceneHotKey");
retire(0x41f580, 0x41f6d4);
redirect(0x41f580, "FormatProfileDialog");
retire(0x43aedc, 0x43b119);
redirect(0x43aedc, "RunJournalPanel");
retire(0x43bec0, 0x43c084);
redirect(0x43bec0, "ResetJournalScroll");
retire(0x43d832, 0x43d9aa);
redirect(0x43d832, "ResetInventoryPages");
retire(0x43ea9b, 0x43ec23);
redirect(0x43ea9b, "PickInventoryEntry");
retire(0x46295c, 0x462ab0);
redirect(0x46295c, "RunSceneEvents");

retire(0x41f819, 0x41fa32);
redirect(0x41f819, "InitHelpSearch");
retire(0x41fa32, 0x41fbdb);
redirect(0x41fa32, "HelpSearchAction");
retire(0x421496, 0x42162f);
redirect(0x421496, "LoadHelpRecord");
retire(0x420580, 0x420768);
redirect(0x420580, "SelectHelpRecord");
discardUnwind(0x530398, 0x4212c0, 0x421496);
retire(0x4212c0, 0x421496);
redirect(0x4212c0, "ShowHelpRecord");
retire(0x42f360, 0x42f4f3);
redirect(0x42f360, "InitTextOptions");
discardUnwind(0x530890, 0x43c180, 0x43c35b);
retire(0x43c180, 0x43c35b);
redirect(0x43c180, "JournalHintTimer");
discardUnwind(0x532288, 0x49bc7b, 0x49be56);
retire(0x49bc7b, 0x49be56);
redirect(0x49bc7b, "InitNoteEntry");
retire(0x49be6c, 0x49c025);
redirect(0x49be6c, "NoteEntryAction");

discardUnwind(0x530488, 0x4270b2, 0x4271de);
retire(0x4270b2, 0x4271de);
redirect(0x4270b2, "CacheTravelThumbnail");
discardUnwind(0x5313b8, 0x468058, 0x468184);
retire(0x468058, 0x468184);
redirect(0x468058, "CacheItemThumbnail");
discardUnwind(0x530968, 0x43fa36, 0x43fc0d);
retire(0x43fa36, 0x43fc0d);
redirect(0x43fa36, "SetCarriedItem");
retire(0x447d40, 0x447edb);
redirect(0x447d40, "FormatItemTitle");
discardUnwind(0x530d60, 0x448ec4, 0x4490c9);
retire(0x448ec4, 0x4490c9);
redirect(0x448ec4, "InitExaminationDialog");
discardUnwind(0x530d90, 0x4490c9, 0x449256);
retire(0x4490c9, 0x449256);
redirect(0x4490c9, "DestroyExaminationDialog");
retire(0x449cd7, 0x449e40);
redirect(0x449cd7, "CloseExaminationDialog");

retire(0x490fcd, 0x491138);
redirect(0x490fcd, "RemovePlayerFiles");
retire(0x491a9a, 0x491c7f);
redirect(0x491a9a, "WriteSaveSlot");
retire(0x44885b, 0x448a46);
redirect(0x44885b, "ConfirmSaveSlot");

retire(0x42826d, 0x4283f3);
redirect(0x42826d, "DrawSelectorChoice");
retire(0x428448, 0x4285d1);
redirect(0x428448, "InitSelectorPanel");
retire(0x4285fd, 0x4287af);
redirect(0x4285fd, "SubmitSelector");
retire(0x4287af, 0x4288fe);
redirect(0x4287af, "HoverSelector");
retire(0x4579bb, 0x457b7d);
redirect(0x4579bb, "RefreshFiveEntries");
retire(0x457f10, 0x45803d);
redirect(0x457f10, "PickFiveEntry");
retire(0x45c37f, 0x45c4ed);
redirect(0x45c37f, "LayoutMediaPrompt");

retire(0x418a9a, 0x418bea);
redirect(0x418a9a, "DrawWordBlanks");
retire(0x41a931, 0x41aacf);
redirect(0x41a931, "PaintWheelTiles");
retire(0x41aacf, 0x41abed);
redirect(0x41aacf, "PaintTileFrame");
retire(0x42683b, 0x4269b9);
redirect(0x42683b, "RefreshTravelNumber");
retire(0x454fe6, 0x455192);
redirect(0x454fe6, "FinishJigsawPanel");
retire(0x48fb53, 0x48fce9);
redirect(0x48fb53, "RefreshTypedLetters");
retire(0x49cd89, 0x49cf52);
redirect(0x49cd89, "MarkGridTarget");

discardUnwind(0x52fca8, 0x409502, 0x409869);
retire(0x409502, 0x409869);
redirect(0x409502, "InitChessBoard");
retire(0x409d29, 0x40a074);
redirect(0x409d29, "DrawTurnMessage");
retire(0x40b232, 0x40b69e);
redirect(0x40b232, "PlayChessMove");
retire(0x40b69e, 0x40b8c2);
redirect(0x40b69e, "PickChessMove");
retire(0x40b961, 0x40bc52);
redirect(0x40b961, "CommitChessTurn");

retire(0x416aae, 0x416cec);
redirect(0x416aae, "ScanDominoBoard");
retire(0x417a97, 0x417cb0);
redirect(0x417a97, "CheckDominoShape");
discardUnwind(0x52ffe0, 0x417f80, 0x4183e4);
retire(0x417f80, 0x4183e4);
redirect(0x417f80, "InitWordBoard");
retire(0x418773, 0x418a9a);
redirect(0x418773, "PaintChangedLetters");
discardUnwind(0x530060, 0x418bea, 0x418e07);
retire(0x418bea, 0x418e07);
redirect(0x418bea, "StartWordBoard");
retire(0x418e07, 0x419205);
redirect(0x418e07, "RemoveWordTile");
retire(0x41943e, 0x4196e6);
redirect(0x41943e, "PressWordBoard");
retire(0x4196e6, 0x4198dc);
redirect(0x4196e6, "DropMagnet");

discardUnwind(0x52fd20, 0x40bed0, 0x40c130);
retire(0x40bed0, 0x40c130);
redirect(0x40bed0, "ConfigIconSetup");
retire(0x40f2d9, 0x40f555);
redirect(0x40f2d9, "PaintWrappedPanel");
discardUnwind(0x52fe18, 0x40ff20, 0x410497);
retire(0x40ff20, 0x410497);
redirect(0x40ff20, "SlotPanelSetup");
retire(0x41a314, 0x41a528);
redirect(0x41a314, "RotateWheels");
retire(0x41b2e3, 0x41b4ef);
redirect(0x41b2e3, "ClickWheelLever");

retire(0x41d612, 0x41d996);
redirect(0x41d612, "PollMotionWindow");
discardUnwind(0x530338, 0x420181, 0x420580);
retire(0x420181, 0x420580);
redirect(0x420181, "PageWindowClick");
retire(0x425e31, 0x42604a);
redirect(0x425e31, "FillTravelPanel");
retire(0x426a87, 0x426d41);
redirect(0x426a87, "TravelToPlace");

retire(0x426d41, 0x427016);
redirect(0x426d41, "SetupCaptionPair");
retire(0x42736c, 0x42754e);
redirect(0x42736c, "UpdateTravelFlags");
retire(0x43188d, 0x431a7b);
redirect(0x43188d, "CenterPuzzleButton");
retire(0x433693, 0x433a18);
redirect(0x433693, "PuzzleShortcut");
retire(0x439789, 0x439a19);
redirect(0x439789, "DigitLockMessage");

discardUnwind(0x5307e8, 0x439c08, 0x439eb5);
retire(0x439c08, 0x439eb5);
redirect(0x439c08, "PlayPairedClips");
retire(0x43b167, 0x43b4e4);
redirect(0x43b167, "ClickTravelJournal");
retire(0x43d3a4, 0x43d72d);
redirect(0x43d3a4, "ClickInventoryList");
retire(0x43e30a, 0x43e5f3);
redirect(0x43e30a, "PressInventoryBag");

retire(0x43ec23, 0x43ee6d);
redirect(0x43ec23, "InventoryScrollBounds");
retire(0x43f103, 0x43f34f);
redirect(0x43f103, "RecomputeInventoryScroll");
retire(0x44492b, 0x444bae);
redirect(0x44492b, "DrawDigitPanel");
retire(0x4481cd, 0x448737);
redirect(0x4481cd, "InitializeSaveStamp");
retire(0x44af6f, 0x44b335);
redirect(0x44af6f, "StartExaminationVoice");

retire(0x44f046, 0x44f334);
redirect(0x44f046, "BuyScriptPoints");
retire(0x4509f8, 0x450c8c);
redirect(0x4509f8, "ShowScoreSummary");
retire(0x4535a4, 0x453827);
redirect(0x4535a4, "ReadLegacyDistanceCue");
retire(0x455192, 0x455375);
redirect(0x455192, "InitializePageControls");
retire(0x455375, 0x4555a1);
redirect(0x455375, "WrapDocumentPages");
retire(0x457d03, 0x457f10);
redirect(0x457d03, "ChangeWordEntry");

discardUnwind(0x531240, 0x45f130, 0x45f455);
retire(0x45f130, 0x45f455);
redirect(0x45f130, "CreateDisplayCanvas");
discardUnwind(0x531368, 0x46238b, 0x46285d);
retire(0x46238b, 0x46285d);
redirect(0x46238b, "InitializeGameTheme");
discardUnwind(0x531390, 0x466ff0, 0x4672da);
retire(0x466ff0, 0x4672da);
redirect(0x466ff0, "InitializeIconBag");
retire(0x46b29a, 0x46b55c);
redirect(0x46b29a, "SelectGameChapter");
retire(0x46b5c4, 0x46b854);
redirect(0x46b5c4, "LoadGameChapter");

discardUnwind(0x5316a0, 0x472ab4, 0x472fa6);
retire(0x472ab4, 0x472fa6);
redirect(0x472ab4, "LoadPuzzleAnimation");
retire(0x472fa6, 0x473283);
redirect(0x472fa6, "SaveAnimationBackground");
retire(0x4741f8, 0x4746bb);
redirect(0x4741f8, "DragPuzzlePath");
discardUnwind(0x531a20, 0x47b475, 0x47b6dd);
retire(0x47b475, 0x47b6dd);
redirect(0x47b475, "ShowSolvedArtwork");
retire(0x47f697, 0x47f8d1);
redirect(0x47f697, "NavigationTap");
retire(0x47fbab, 0x47ff2a);
redirect(0x47fbab, "DrawStatusBadge");

retire(0x48d692, 0x48d988);
redirect(0x48d692, "SettleBoardPiece");
retire(0x48dbbd, 0x48de01);
redirect(0x48dbbd, "ReadMovieSequence");
retire(0x48f3f4, 0x48f6a2);
redirect(0x48f3f4, "LetterPanelKey");
retire(0x48f6a2, 0x48f96e);
redirect(0x48f6a2, "PasswordPanelMessage");
retire(0x490cad, 0x490ea9);
redirect(0x490cad, "CheckQueenBoard");
retire(0x49154c, 0x4917d6);
redirect(0x49154c, "RestoreSavedProfile");

discardUnwind(0x532008, 0x491d40, 0x492180);
retire(0x491d40, 0x492180);
redirect(0x491d40, "InitializeActorPanel");
retire(0x492489, 0x49267d);
redirect(0x492489, "TickGridActor");
retire(0x493b27, 0x493d3e);
redirect(0x493b27, "HighlightGridDots");
retire(0x493d3e, 0x493efe);
redirect(0x493d3e, "RestoreGridDots");
discardUnwind(0x532080, 0x494611, 0x4948df);
retire(0x494611, 0x4948df);
redirect(0x494611, "StartActorGrid");
retire(0x494d16, 0x494f5f);
redirect(0x494d16, "AcquireGridActor");
retire(0x495073, 0x495317);
redirect(0x495073, "ActorGridKey");
retire(0x4961c2, 0x496384);
redirect(0x4961c2, "SetGridActorPose");

discardUnwind(0x532148, 0x498f40, 0x499246);
retire(0x498f40, 0x499246);
redirect(0x498f40, "InitializeConfigGallery");
retire(0x4b7d0c, 0x4b7fdd);
redirect(0x4b7d0c, "DefaultIndexedPalette");
retire(0x4b7fdd, 0x4b8510);
redirect(0x4b7fdd, "LoadDevicePalette");
retire(0x4ba732, 0x4ba99b);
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
