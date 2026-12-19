extern "C" void __fastcall UpdateAtmButtons(P self,void *,int present)
{
    auto points = game<POINT *>(0x53aab8);
    bool changed = false;
    for (int i=0;i<8;++i) {
        if (self[0x122b+i]==self[0x1233+i]) continue;
        P sheet = at<P>(self,0x120b+4*i);
        if (!sheet) continue;
        int height = at<int>(sheet,12)/3;
        int top = height*self[0x122b+i];
        raster::Region frame{0,top,at<int>(sheet,8)-1,top+height-1};
        for (int offset : {0x101,0x105})
            CopyCanvasRegion(at<P>(self,offset),nullptr,points[i].x,points[i].y,sheet,frame);
        changed = true;
    }
    if (!present || !changed) return;
    P last = at<P>(self,0x1227);
    if (!last) return;
    raster::Region all{points[0].x,points[0].y,points[7].x+at<int>(last,8)-1,
                       points[7].y+at<int>(last,12)/3-1};
    controlPaint::Paint paint(nullptr);
    puzzle::keyArtwork(paint.canvas);
    CopyCanvasRegion(paint.canvas,nullptr,at<int>(self,0x14)+all.left,at<int>(self,0x18)+all.top,
                     at<P>(self,0x101),all);
    memcpy(self+0x1233,self+0x122b,8);
}

extern "C" void __fastcall PaintGearFrame(P self,void *,P canvas,P gear)
{
    using views::invoke;
    int tick = at<int>(gear,28), x = at<int>(gear,4), y = at<int>(gear,8);
    bool screen = canvas==at<P>(puzzle::manager(),0x1c);
    auto layer = [&](int image,int bounds,int period,int cols,int left,int top) {
        int count = at<int>(gear,period), columns = at<int>(gear,cols);
        if (count<=0 || columns<=0) return;
        int frame = tick%count;
        auto tile = at<raster::Region>(gear,bounds);
        int sx = tile.width()*(frame%columns), sy = tile.height()*(frame/columns);
        raster::Region source{sx,sy,sx+tile.width()-1,sy+tile.height()-1};
        CopyCanvasRegion(canvas,nullptr,left,top,at<P>(gear,image),source);
    };
    if (screen) invoke(gameEntry::beginWindowPaint,puzzle::manager(),P{});
    layer(0,12,36,40,x,y);
    if (screen) invoke(gameEntry::finishWindowPaint,puzzle::manager());
    int kind = at<int>(gear,32);
    if (kind==34) invoke(0x41a931,self,canvas,gear,game<P>(0x53abc0));
    if (!at<P>(gear,48)) return;
    if (screen) invoke(gameEntry::beginWindowPaint,puzzle::manager(),P{});
    layer(48,72,60,64,x+at<int>(gear,52),y+at<int>(gear,56));
    P pin = at<P>(self,0x179);
    P point = game<P>(kind==32 ? 0x53ab38 : 0x53ab78)+2*tick;
    BlitCanvas(canvas,nullptr,x+point[0]-at<int>(pin,8)/2,y+point[1]-at<int>(pin,12)/2,pin);
    if (screen) invoke(gameEntry::finishWindowPaint,puzzle::manager());
}
