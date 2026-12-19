namespace brainBoard {
using raster::Region;

static Region shifted(Region r,int x,int y)
{
    return {r.left+x,r.top+y,r.right+x,r.bottom+y};
}

// Puzzle paints can read earlier sprites. Composite in board order and
// preserve the exact keyed canvas underneath each sprite until removed.
struct BoardSprite {
    P owner, board, backing;
    Region tile;
    int slotY;

    void restore(int x, int y) const {
        CopyCanvasRegion(board,nullptr,x,y,backing,shifted(tile,0,slotY));
        views::dispatch(owner,0xf0,shifted(tile,x,y));
    }
    void place(int x, int y, P sheet, int frameY) const {
        Region area = shifted(tile,x,y);
        CopyCanvasRegion(backing,nullptr,0,slotY,board,area);
        CopyCanvasRegion(board,nullptr,x,y,sheet,shifted(tile,0,frameY));
        views::dispatch(owner,0xf0,area);
    }
};

extern "C" void __fastcall PaintBrainActor(P self,void *,P actor,int flags)
{
    P board = at<P>(self,0x101), backing = at<P>(self,0x59c);
    Region tile = at<Region>(self,0x5a0);
    BoardSprite sprite{self,board,backing,tile,tile.height()*at<int>(actor,0)};
    int &x = at<int>(actor,0x56), &y = at<int>(actor,0x5a);
    puzzle::keyArtwork(board);
    if (flags&1) {
        if (x>=0 && y>=0) sprite.restore(x,y);
        if (actor[0x5f]&4) {
            actor[0x5f] = 0;
            --at<int>(self,0x5b4);
        }
    }
    if (flags&2) {
        x = at<int>(actor,4)-4;
        y = at<int>(actor,8)-4;
        int frame = at<int>(actor,0x11);
        sprite.place(x,y,at<P>(self,0x598),frame*tile.height());
    }
}

extern "C" void __fastcall PaintBrainTarget(P self,void *,int flags)
{
    P board = at<P>(self,0x101);
    Region tile = at<Region>(self,0xb60);
    puzzle::keyArtwork(board);
    if (flags&1) CopyCanvasRegion(board,nullptr,221,178,at<P>(self,0xb5c),tile);
    if (flags&2) {
        int frame = at<int>(self,0xb70);
        CopyCanvasRegion(board,nullptr,221,178,at<P>(self,0xb58),shifted(tile,0,frame*tile.height()));
    }
    views::dispatch(self,0xf0,shifted(tile,221,178));
}

extern "C" void __fastcall PaintBrainPointer(P self,void *,int x,int y,int flags)
{
    P board = at<P>(self,0x101), backing = at<P>(self,0x57c);
    Region &tile = at<Region>(self,0x580);
    int &left = at<int>(self,0x590), &top = at<int>(self,0x594);
    if ((flags&1) && tile.width()>1) {
        BoardSprite{self,board,backing,tile,0}.restore(left,top);
    }
    if (!(flags&2)) return;
    puzzle::keyArtwork(board);
    P sheet;
    int offset;
    if (at<int>(self,0x4db)<0) {
        int heading = views::invoke<int>(0x41377c,self,x,y);
        P hotspot = game<P>(0x53a7a0)+2*heading;
        left = x-hotspot[0];
        top = y-hotspot[1];
        tile = at<Region>(self,0x4f7);
        sheet = at<P>(self,0x4f3);
        offset = heading*49;
    } else {
        left = x-4;
        top = y-4;
        tile = at<Region>(self,0x50b);
        sheet = at<P>(self,0x507);
        offset = tile.height()*at<int>(self,0x51b);
    }
    BoardSprite{self,board,backing,tile,0}.place(left,top,sheet,offset);
    if (x>=216 && x<=230 && y>=176 && y<=190) {
        *game<P>(0x5677f7) = 1;
        views::invoke(gameEntry::endDialog,self,0);
    }
}
}
