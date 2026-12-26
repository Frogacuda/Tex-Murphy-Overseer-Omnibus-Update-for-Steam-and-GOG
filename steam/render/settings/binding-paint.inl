namespace bindings {
using views::invoke;
using views::dispatch;
using raster::Region;
static void colorFrom(P canvas,P color) {
    Pixel value{};
    dispatch(canvas,0x2c,&value,unsigned(color[0])|(color[1]<<8)|(color[2]<<16));
}
static void outline(P self,P canvas,P control,bool selected) {
    if (!control) return;
    raster::state(canvas).filled=0;
    colorFrom(canvas,self+(selected?0x10d:0x110));
    Region r=at<Region>(control,0x14);
    invoke(gameEntry::drawCanvasRectangle,canvas,r.left-1,r.top-1,r.right+1,r.bottom+1);
}
extern "C" void __fastcall PaintBindingRow(P self,void *,P slot) {
    P control=at<P>(slot,0);
    if (!control) return;
    controlPaint::Paint paint(nullptr);
    P canvas=paint.canvas;
    actionIcons::rgb(canvas,16,16,16);
    raster::state(canvas).filled=1;
    Region r=at<Region>(control,0x14);
    invoke(gameEntry::drawCanvasRectangle,canvas,r);
    int selected=at<int>(self,0x1ef);
    outline(self,canvas,control,selected>=0 && at<P>(row(self,selected),0)==control);
    if (P label=dispatch<P>(control,0xcc)) {
        int index=invoke<int>(0x45991c,self,control);
        if (index>=0 && row(self,index)[8]==1) colorFrom(canvas,self+0x59);
        else actionIcons::rgb(canvas,255,0,0);
        raster::state(canvas).penX=r.left+10;
        raster::state(canvas).penY=r.top+2;
        invoke(gameEntry::drawText,canvas,label,0);
    }
}
extern "C" void __fastcall SelectBindingRow(P self,void *,int next) {
    int &current=at<int>(self,0x1ef);
    if (current==next) return;
    controlPaint::Paint paint(nullptr);
    if (current>=0) outline(self,paint.canvas,at<P>(row(self,current),0),false);
    current=next;
    if (current>=0) outline(self,paint.canvas,at<P>(row(self,current),0),true);
}
}
