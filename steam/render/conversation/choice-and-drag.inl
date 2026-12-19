namespace choicePanel {
using views::invoke;
using raster::Region;

extern "C" P __fastcall InitResponsePanel(P self,void *,P parent)
{
    at<Region>(self,0x14) = {};
    at<P>(self,0) = game<P>(0x52a000);
    at<int>(self,12) = 0;
    invoke(0x4bec1f,self,0,0,0,0,parent,-1,2);
    at<P>(self,0) = game<P>(0x52b3c8);
    memset(self+0x84,0,0x2b2-0x84);
    for (int i=0;i<5;++i) invoke(0x42f0d0,self+0x22e+i*16);
    at<int>(self,0x292) = 250;
    at<int>(self,0x29e) = -1;
    at<P>(self,0x222) = LoadPanelArt(nullptr,game<char *>(0x53b890));
    P font = at<P>(self,0x22a) = invoke<P>(gameEntry::readSmoothFont,gameAbi::slot(gameSlot::resources),game<P>(0x53b8b0),game<P>(0x53b8a0));
    int height = at<P>(font,0)[9];
    at<int>(self,0x29a) = height/8;
    at<int>(self,0x296) = height+2*(height/8);
    P settings = gameAbi::slot(gameSlot::settings);
    at<int>(self,0x2ae) = at<int>(settings,0x169);
    if (settings[0x1d4]&1) {
        *game<int *>(0x53b888) = 2;
        *game<int *>(0x53b88c) = 3;
    }
    P screen = at<P>(puzzle::manager(),0x1c);
    int x = at<int>(self,0x2a6) = at<int>(screen,8)-252;
    int y = at<int>(self,0x2aa) = at<int>(screen,12)-5*at<int>(self,0x296)-2* *game<int *>(0x53b888);
    invoke(0x4bf8c0,self,x,y);
    invoke(gameEntry::setRestore,self);
    return self;
}

extern "C" void __fastcall ChooseDialogRow(P self,void *,int x,int y)
{
    Region bounds = at<Region>(self,0x14);
    for (int i=0;i<at<int>(self,0x28e) && i<5;++i) {
        Region hit = at<Region>(self,0x22e+16*i);
        if (!((gameAbi::slot(gameSlot::settings))[0x1d4]&1)) {
            int height = at<int>(self,0x296);
            int top = bounds.top+height*i+3;
            hit = {bounds.left+*game<int *>(0x53b888)+3,top,bounds.left+bounds.width(),top+height-6};
        }
        if (x<hit.left || x>hit.right || y<hit.top || y>hit.bottom) continue;
        views::dispatch(self,0xd4);
        invoke(0x42ecd8,self,i);
        break;
    }
}
}

namespace pieceDrag {
using raster::Region;
using views::invoke;
using views::dispatch;

static bool overlap(Region a,Region b)
{
    return a.left<=b.right && b.left<=a.right && a.top<=b.bottom && b.top<=a.bottom;
}

extern "C" void __fastcall ConstrainDraggedPiece(P self,void *,int fromX,int fromY,Region piece,int *x,int *y)
{
    P panel = at<P>(self,0x10c8);
    if (!panel) return;
    Region box = at<Region>(panel,0x14);
    int dx = *x-fromX, dy = *y-fromY;
    auto moved = brainBoard::shifted(piece,dx,dy);
    if (!overlap(moved,box)) return;
    if (dx && dy && overlap(piece,box)) { *x=fromX; *y=fromY; }
    else if (!dy) *x -= moved.right-box.left+1;
    else if (!dx) *y += box.bottom-moved.top+1;
    else {
        // Retrace the drag using the original signed 16.16 increments.
        int steps = std::max(abs(dx),abs(dy));
        auto sx = 65536LL*dx/steps, sy = 65536LL*dy/steps;
        for (int i=1;i<=steps;++i) {
            int backX = int((i*sx)>>16), backY = int((i*sy)>>16);
            if (overlap(brainBoard::shifted(moved,-backX,-backY),box)) continue;
            *x -= backX;
            *y -= backY;
            break;
        }
    }
    invoke(gameEntry::positionGamePointer,puzzle::cursor(),*x,*y);
}

extern "C" void __fastcall AvoidPuzzleReadout(P self,void *,P piece)
{
    P panel = at<P>(self,0x10c8);
    if (!panel) return;
    Region box = at<Region>(panel,0x14);
    auto &r = at<Region>(piece,8);
    if (!overlap(r,box)) return;
    P screen = at<P>(puzzle::manager(),0x1c);
    int dx = box.left<at<int>(screen,8)/2 ? box.right-r.left+1 : box.left-r.right-1;
    int dy = box.top<at<int>(screen,12)/2 ? box.bottom-r.top+1 : box.top-r.bottom-1;
    if (abs(dx)>abs(dy)) dx = 0;
    else dy = 0;
    r = brainBoard::shifted(r,dx,dy);
}

extern "C" void __fastcall MovePickedPiece(P self,void *,int x,int y)
{
    auto &forwarding = *game<int *>(0x53bef8);
    if (forwarding) return;
    P piece = at<P>(self,0x544);
    if (!piece) {
        P manager = puzzle::manager();
        invoke(gameEntry::setFocusCapture,manager,0,0);
        P child = invoke<P>(gameEntry::findWindowAtPoint,manager,self,x,y);
        if (child && child!=self) {
            forwarding = 1;
            dispatch(child,0x5c,x,y);
            forwarding = 0;
        }
        invoke(gameEntry::setFocusCapture,manager,self,1);
        dispatch(self,0xac);
        return;
    }
    Region r = brainBoard::shifted(at<Region>(piece,8),at<int>(self,0x14),at<int>(self,0x18));
    if (r.left>r.right) std::swap(r.left,r.right);
    if (r.top>r.bottom) std::swap(r.top,r.bottom);
    int oldX = at<int>(self,0x10d), oldY = at<int>(self,0x111);
    ConstrainDraggedPiece(self,nullptr,oldX,oldY,r,&x,&y);
    if (x!=oldX || y!=oldY) invoke(0x4311c6,self,x,y);
}
}

extern "C" void __fastcall AddResponseChoice(P self, void *, const char *text, int style)
{
    using raster::Region;
    int &count=at<int>(self,0x28e);
    if (!text || !*text || unsigned(count)>=5) return;
    char *row=reinterpret_cast<char *>(self+0x84+82*count);
    strncpy_s(row,81,text,_TRUNCATE);
    row[81]=static_cast<char>(style);
    int padding=*game<int *>(0x53b888), line=at<int>(self,0x296);
    int &width=at<int>(self,0x292);
    int measured=views::invoke<int>(gameEntry::smoothTextWidth,at<P>(self,0x22a),row);
    width=(std::max)(width,at<int>(at<P>(self,0x222),8)+2*padding+measured+13);
    ++count;
    P screen=at<P>(puzzle::manager(),0x1c);
    int right=at<int>(screen,8)-2, height=count*line+2*padding;
    int top=at<int>(self,0x18);
    if ((gameAbi::slot(gameSlot::settings))[0x1d4]&1) {
        top=at<int>(screen,12)-height;
        for (int i=0;i<count;++i) {
            int y=top+padding+i*line;
            at<Region>(self,0x22e+16*i)={right-width+padding,y,right-padding,y+line};
        }
        if (count>=4) views::invoke(gameEntry::closeMovie,gameAbi::slot(gameSlot::movies),1);
    }
    at<Region>(self,0x14)={right-width,top,right,top+height};
}
