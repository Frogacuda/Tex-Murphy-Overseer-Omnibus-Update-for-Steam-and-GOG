namespace dominoBoard {
using views::invoke;
using views::dispatch;
using raster::Region;

extern "C" void __fastcall PlaceDomino(P self,void *,P tile)
{
    if (tile[0x25]&0x40) return;
    auto box = at<Region>(tile,8);
    int x = at<int>(tile,0x18), y = at<int>(tile,0x1c);
    int tolerance = at<int>(self,0x115);
    if (abs(box.left-x)>tolerance || abs(box.top-y)>tolerance ||
        x+box.width()>590 || y+box.height()>410) return;
    int col = (x-110)/60, row = (y-110)/60;
    int width = box.width()/60, height = box.height()/60;
    if (col<0 || row<0 || col+width>8 || row+height>5) return;
    // Check the complete footprint before committing either occupancy map.
    P cells = self+0x120b, masks = self+0x1233;
    for (int i=row;i<row+height;++i)
        for (int j=col;j<col+width;++j)
            if (cells[8*i+j]!=255) return;
    for (int i=row;i<row+height;++i)
        for (int j=col;j<col+width;++j) {
            cells[8*i+j] = tile[0];
            masks[i] |= BYTE(1u<<j);
        }
}

extern "C" void __fastcall HighlightDomino(P self,void *,P tile,Region *empty)
{
    int x = at<int>(self,0x14), y = at<int>(self,0x18);
    Region r = tile ? at<Region>(tile,8) : *empty;
    {
        controlPaint::Paint paint(nullptr);
        P canvas = paint.canvas;
        puzzle::keyArtwork(canvas);
        controlPaint::pen(self,canvas,0x1238);
        raster::state(canvas).filled = 0;
        invoke(gameEntry::drawCanvasRectangle,canvas,x+std::min(r.left,r.right),y+std::min(r.top,r.bottom),
               x+std::max(r.left,r.right),y+std::max(r.top,r.bottom));
    }
    auto pump = game<void(__cdecl *)(int,int)>(gameEntry::waitPuzzleInput);
    if (!(self[0x11fd]&2)) {
        int cx{},cy{};
        invoke(gameEntry::readCursorPosition,puzzle::cursor(),&cx,&cy);
        invoke(0x4d4eb4,puzzle::cursor(),Region{cx,cy,cx,cy});
        invoke(gameEntry::playPuzzleNarration,self,96,26,2);
        self[0x11fe] = 2;
        while (self[0x11fe]) pump(200,2);
        if (P speech = at<P>(self,0x1203)) {
            dispatch(speech,0xa8,1);
            puzzle::dispose(speech,0x9c);
            at<P>(self,0x1203) = nullptr;
        }
        invoke(0x4d4eee,puzzle::cursor());
    } else pump(500,2);
    controlPaint::Paint paint(nullptr);
    if (tile) invoke(0x434ad0,self,tile);
    else CopyCanvasRegion(paint.canvas,nullptr,x+r.left,y+r.top,at<P>(self,0x105),r);
}
}
