#pragma pack(push,1)
struct PieceBoard {
    char prefix[0x115];
    int tolerance, count;
    char gap[4];
    int variant;
    char reserved[0x13c-0x125];
    struct Point { short x,y; } targets[256];
    int alternate;
    char beforePieces[8];
    AnchoredArea pieces[50];

    static __forceinline bool placed(const AnchoredArea& piece,int x,int y,int margin)
    {
        int dx=piece.bounds.left-x, dy=piece.bounds.top-y;
        return dx>=-margin && dx<=margin && dy>=-margin && dy<=margin;
    }
    int Check();
};
struct MagicSquare : PieceBoard { int Check(); };
#pragma pack(pop)

int PieceBoard::Check()
{
    int i=0;
    for (;i<count;++i) {
        auto& piece=pieces[i];
        if (piece.snapBlocked || !placed(piece,piece.x,piece.y,tolerance)) break;
    }
    // Two boards also accept a second layout, with two pixels of extra slack.
    if (i!=count) {
        if (variant!=3 && variant!=5) return 0;
        for (i=0;i<count;++i) {
            auto& piece=pieces[i];
            auto& target=targets[alternate+i];
            if (piece.snapBlocked!=4 || !placed(piece,target.x,target.y,tolerance+2)) return 0;
        }
    }
    scriptBytes[0]=1;
    return 1;
}

int MagicSquare::Check()
{
    if (count!=9) return 0;
    int cells[9];
    for (int& cell:cells) cell=99;
    for (int i=0;i<9;++i) {
        auto& piece=pieces[i];
        if (piece.index>=9 || !placed(piece,piece.x,piece.y,tolerance)) return 0;
        cells[piece.index]=3+i;
    }
    // Tiles numbered 3 through 11 must total 21 along all eight lines.
    for (int i=0;i<3;++i) {
        int row=i*3;
        if (cells[row]+cells[row+1]+cells[row+2]!=21 ||
            cells[i]+cells[i+3]+cells[i+6]!=21) return 0;
    }
    if (cells[0]+cells[4]+cells[8]!=21 || cells[2]+cells[4]+cells[6]!=21) return 0;
    scriptBytes[0]=1;
    return 1;
}
