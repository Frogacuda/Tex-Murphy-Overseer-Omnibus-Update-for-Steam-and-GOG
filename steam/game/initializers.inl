// These are views of the portions initialized by the array constructors.
// Leave the other bytes alone. Callers may have written them already.
#pragma pack(push, 1)
struct SlotPanelItem {
    char reserved[4];
    int first[2];
    char gap[0x56 - 12];
    int second[2];
    SlotPanelItem();
};
SlotPanelItem::SlotPanelItem() : first{}, second{} {}

struct GearPanelItem {
    char reserved[12];
    int first[4];
    char gap[0x48 - 28];
    int second[4];
    GearPanelItem();
};
GearPanelItem::GearPanelItem() : first{}, second{} {}

struct GearPanelRegion {
    char reserved[16];
    int values[4];
    GearPanelRegion();
};
GearPanelRegion::GearPanelRegion() : values{} {}

struct TravelItem {
    char reserved[4];
    int values[6];
    TravelItem();
};
TravelItem::TravelItem() : values{} {}

struct RegionItem {
    char reserved[8];
    int values[6];
    RegionItem();
};
RegionItem::RegionItem() : values{} {}

struct SelectionItem {
    int resourceId;
    int values[8];
    SelectionItem();
};
SelectionItem::SelectionItem() : values{} {}

struct PanelPair {
    char reserved[0x24];
    int values[8];
    PanelPair();
};
PanelPair::PanelPair() : values{} {}

struct ClipRecord {
    unsigned char first, reserved, second;
    char gap[28];
    int values[5];
    unsigned char last;
    ClipRecord();
};
ClipRecord::ClipRecord() : first(0), second(0), values{}, last(0) {}

struct VolumePoint {
    float x, y, z, w;
    VolumePoint();
};
VolumePoint::VolumePoint() : w(1.0f) {}

struct ViewRecord {
    int first[3];
    char gap[8];
    int second[2];
    int reserved, last;
    ViewRecord();
};
ViewRecord::ViewRecord() : first{}, second{}, last(0) {}
#pragma pack(pop)
