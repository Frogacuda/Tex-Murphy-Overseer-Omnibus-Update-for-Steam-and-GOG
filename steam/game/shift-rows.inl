struct ShiftSurface {
    struct Operations {
        void* reserved;
        unsigned char** (__thiscall* at)(ShiftSurface*, unsigned char**, int, int);
    } *ops;
    int reserved[3], bits, pitch;
    void Shift(int,int,int,int,int,int);
};

void ShiftSurface::Shift(int x, int y, int destX, int destY, int width, int height)
{
    if (destY == y && destX == x) return;
    const unsigned bytes = ((bits+1)>>3)*unsigned(width);
    const bool backwards = destY > y;
    const int last = backwards ? height-1 : 0;
    unsigned char *a, *b;
    auto* from = *ops->at(this,&a,x,y+last);
    auto* to = *ops->at(this,&b,destX,destY+last);
    for (int row=0; row<height; ++row) {
        // Only a rightward move within one row needs a reverse copy.
        if (destY == y && destX > x) moveItemBytes(to,from,bytes);
        else __movsb(to,from,bytes);
        from += backwards ? -pitch : pitch;
        to += backwards ? -pitch : pitch;
    }
}
