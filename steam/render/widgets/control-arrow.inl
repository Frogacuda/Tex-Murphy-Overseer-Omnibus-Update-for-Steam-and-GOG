extern "C" void __fastcall PaintControlArrow(P self,void *,controlPaint::DrawItem *event)
{
    using namespace controlPaint;
    if (self[0x2c]&8) return;
    Paint paint(event->control);
    P canvas=paint.canvas;
    if (!canvas) return;
    Region bounds=event->bounds;
    Region edge{bounds.left+1,bounds.top+1,bounds.right-1,bounds.bottom-1};
    int id=event->id;
    bool label=id>=2820 && id<=2827;
    bool down=event->data==4;
    auto frame=[&](int address) { views::invoke(address,self,canvas,edge); };
    if (!label) frame(down?gameEntry::lowerBorder:gameEntry::raiseBorder);
    SelectCanvasRaster(canvas,nullptr,0,-1);
    pen(self,canvas,0x50);
    at<int>(canvas,0x58)=1;
    DrawCanvasRectangle(canvas,nullptr,edge.left+1,edge.top+1,edge.right-1,edge.bottom-1);
    if (label) {
        frame(gameEntry::lowerBorder);
        P font=at<P>(self,0x105), text=views::dispatch<P>(event->control,0xcc);
        if (!font || !text) return;
        at<Pixel>(canvas,0x90)=*game<Pixel *>(0x594008);
        int width=views::invoke<int>(gameEntry::smoothTextWidth,font,text);
        position(canvas,edge.left+(bounds.width()-width)/2,edge.top+(bounds.height()-at<P>(font,0)[9])/2);
        views::invoke(gameEntry::drawText,canvas,text,0);
        return;
    }
    bool up=id>=2810 && id<=2817;
    if (!up && (id<2800 || id>2807)) return;
    at<Pixel>(canvas,0x90)=*game<Pixel *>(0x594058);
    int x=edge.left+(edge.width()-2)/2+down;
    int step=up?1:-1;
    int y=edge.top+(edge.height()-2)/2+down+(up?-4:3);
    Pixel saved{};
    views::invoke(gameEntry::drawCanvasPixel,canvas,&saved,x,y);
    for (int i=1;i<=3;++i) {
        position(canvas,x-i,y+step*i);
        CanvasLineTo(canvas,nullptr,x+i,y+step*i);
    }
    DrawCanvasRectangle(canvas,nullptr,x-1,y+(up?4:-7),x+1,y+(up?7:-4));
}
