// Each startup table entry sets one record or initializes one array.
struct InitialRegion { int left, top, right, bottom; };
struct InitialPoint { int x, y; };
struct TransformSlot { float xyz[3], w; char reserved[32]; };

extern "C" InitialRegion region563928;
extern "C" void setRegion563928()
{
    region563928 = { 390, 270, 431, 429 };
}
extern "C" void initializeRegion557BD8() { setRegion563928(); }

extern "C" InitialRegion region563918;
extern "C" void setRegion563918()
{
    region563918 = { 568, 270, 610, 429 };
}
extern "C" void initializeRegion557BC8() { setRegion563918(); }

extern "C" InitialRegion region5643F8;
extern "C" void setRegion5643F8()
{
    region5643F8 = { 0, 0, 42, 15 };
}
extern "C" void initializeRegion558690() { setRegion5643F8(); }

extern "C" InitialRegion region564408;
extern "C" void setRegion564408()
{
    region564408 = { 0, 0, 139, 138 };
}
extern "C" void initializeRegion5586A0() { setRegion564408(); }

extern "C" InitialRegion region564B38;
extern "C" void setRegion564B38()
{
    region564B38 = { 89, 83, 549, 392 };
}
extern "C" void initializeRegion558DC0() { setRegion564B38(); }

extern "C" InitialRegion region5671F8;
extern "C" void setRegion5671F8()
{
    region5671F8 = { 117, 18, 172, 54 };
}
extern "C" void initializeRegion55B2E0() { setRegion5671F8(); }

extern "C" InitialPoint point5671D8;
extern "C" void setPoint5671D8()
{
    point5671D8 = { 144, 35 };
}
extern "C" void initializePoint55B2C0() { setPoint5671D8(); }

extern "C" InitialPoint point567210;
extern "C" void setPoint567210()
{
    point567210 = { 27, 20 };
}
extern "C" void initializePoint55B2F8() { setPoint567210(); }

extern "C" InitialRegion region5671E8;
extern "C" void setRegion5671E8()
{
    region5671E8 = { 145, 22, 215, 69 };
}
extern "C" void initializeRegion55B2D0() { setRegion5671E8(); }

extern "C" InitialPoint point5671E0;
extern "C" void setPoint5671E0()
{
    point5671E0 = { 179, 45 };
}
extern "C" void initializePoint55B2C8() { setPoint5671E0(); }

extern "C" InitialPoint point567208;
extern "C" void setPoint567208()
{
    point567208 = { 48, 45 };
}
extern "C" void initializePoint55B2F0() { setPoint567208(); }

extern "C" InitialRegion region569640;
extern "C" void setRegion569640()
{
    region569640 = { 0, 0, 328, 199 };
}
extern "C" void initializeRegion55D728() { setRegion569640(); }

extern "C" InitialPoint pairs58D9C0[400];
extern "C" void setPairs58D9C0()
{
    for (auto& item : pairs58D9C0) item = { 0, 0 };
}
extern "C" void initializePairs581AA8() { setPairs58D9C0(); }

extern "C" InitialPoint pairs58C738[400];
extern "C" void setPairs58C738()
{
    for (auto& item : pairs58C738) item = { 0, 0 };
}
extern "C" void initializePairs580820() { setPairs58C738(); }

extern "C" InitialPoint pairs5878C8[16];
extern "C" void setPairs5878C8()
{
    for (auto& item : pairs5878C8) item = { 0, 0 };
}
extern "C" void initializePairs57B9B0() { setPairs5878C8(); }

extern "C" InitialPoint pairs587A38[16];
extern "C" void setPairs587A38()
{
    for (auto& item : pairs587A38) item = { 0, 0 };
}
extern "C" void initializePairs57BB20() { setPairs587A38(); }

extern "C" InitialPoint pairs587948[16];
extern "C" void setPairs587948()
{
    for (auto& item : pairs587948) item = { 0, 0 };
}
extern "C" void initializePairs57BA30() { setPairs587948(); }

extern "C" TransformSlot transforms596688[104];
extern "C" void setTransforms596688()
{
    for (auto& item : transforms596688) item.w = 1.0f;
}
extern "C" void initializeTransforms58A768() { setTransforms596688(); }

extern "C" TransformSlot transforms595308[104];
extern "C" void setTransforms595308()
{
    for (auto& item : transforms595308) item.w = 1.0f;
}
extern "C" void initializeTransforms5893E8() { setTransforms595308(); }
