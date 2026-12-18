#pragma once
struct CameraVector;
struct CameraMatrix;
struct PoseSource {
    unsigned prefix[7];
    float local[3];
    CameraMatrix* matrix();
};
struct PoseOwner {
    unsigned reserved;
    PoseSource* source;
    void origin(CameraVector*);
};

struct MarkPosition { unsigned x, y, z; };
struct TreeOwner {
    struct Limits {
        unsigned prefix[0x94/4];
        int planes, vertices, segments, marks, dividers;
    };
    unsigned reserved;
    Limits* limits;
};

// The high bit distinguishes an inserted mark from an original tree node.
struct RegionTree {
    struct Links { unsigned short first, second; };
    struct Node { unsigned short reserved; Links links; char tail[30]; };
#pragma pack(push, 2)
    struct Record { Links links; unsigned short parent; MarkPosition position; };
#pragma pack(pop)
    struct Divider { unsigned words[5]; };
    template<class T> struct Table {
        int capacity, count;
        T* entries;
    };
    unsigned prefix[0x2c/4];
    Node* nodes;
    Table<void> planes, vertices, segments;
    Table<Divider> dividers;
    Table<Record> marks;
    void* auxiliary;
    MarkPosition point;
    unsigned flags;
    MarkPosition *begin, *end;

    void release();
    int collect(MarkPosition, unsigned, MarkPosition*);
    void visit(int, int);
    void trim(TreeOwner*);
    void split(MarkPosition*, void*, MarkPosition**, MarkPosition**);
    unsigned add(int, MarkPosition*);
    void insertNode(int, MarkPosition*);
    void insert(int, MarkPosition*);
};
static_assert(sizeof(RegionTree::Node) == 36 && sizeof(RegionTree::Record) == 18);
static_assert(sizeof(RegionTree) == 0x88);
