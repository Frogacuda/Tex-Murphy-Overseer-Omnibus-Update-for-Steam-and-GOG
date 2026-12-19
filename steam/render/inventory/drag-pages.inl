namespace dragPages
{
using raster::Region;
using views::dispatch;
using views::invoke;
extern "C" void __fastcall PlayPairedClips(P s, void *)
{
    auto clip = []() {
        P obj = helpEvents::allocate(179);
        if (obj)
            invoke(0x472930, obj);
        return obj;
    };
    P &first = at<P>(s, 0x4e8), &second = at<P>(s, 0x4ec);
    {
        controlPaint::Paint paint(nullptr);
        first = clip();
        second = nullptr;
        if (first && invoke<int>(gameEntry::loadPuzzleAnimation, first, game<P>(0x53c564), game<P>(0x53c554), paint.canvas,
                                 at<int>(s, 0x14) + 125, at<int>(s, 0x18) + 155, 256, 0))
        {
            second = clip();
            if (second)
            {
                invoke(gameEntry::loadPuzzleAnimation, second, game<P>(0x53c580), game<P>(0x53c570), paint.canvas, at<int>(s, 0x14),
                       at<int>(s, 0x18) + 173, 256, 0);
                invoke(gameEntry::saveAnimationBackground, first, 1);
                invoke(gameEntry::saveAnimationBackground, second, 1);
                invoke(0x4c801f, gameAbi::slot(gameSlot::windows), s, 0, 108);
                at<int>(s, 0x84) = 0;
                while (!at<int>(s, 0x84))
                    DialogDispatch(gameAbi::slot(gameSlot::windows));
                invoke(0x4c7f95, gameAbi::slot(gameSlot::windows), s, 0);
            }
        }
    }
    for (P obj : {second, first})
        if (obj)
        {
            invoke(0x47298f, obj);
            helpEvents::release(obj);
        }
    first = second = nullptr;
}

static int visible(P s)
{
    return at<int>(s, 0x90) == 5 || at<int>(s, 0x90) == 6 || at<int>(s, 0x94);
}
static void refreshBag(P s)
{
    invoke(gameEntry::refreshInventorySlots, *game<P *>(0x53f578), visible(s));
}

static void click(P s, P control, bool journal)
{
    int id = at<int>(control, 0x24);
    if (id == 2)
    {
        int x = at<int>(control, 0x14) - at<int>(s, 0x14), y = at<int>(control, 0x18) - at<int>(s, 0x18);
        bool open = !at<int>(s, 0x94);
        invoke(0x406260, s, int(open));
        invoke(0x484432, control, open ? 4 : 2, journal ? at<P>(s, 0x104) : at<P>(s, 0xf0), x, y);
    }
    else if (id == 3)
        invoke(gameEntry::resumePanelTransition, s, 1, 1);
    else if (id == 4 && journal && at<int>(s, 0x10c))
    {
        StopCue(gameAbi::slot(gameSlot::mixer), nullptr, at<int>(gameAbi::slot(gameSlot::script), 0x98d));
        at<int>(gameAbi::slot(gameSlot::script), 0x98d) = -1;
        invoke(0x426a87, *game<P *>(0x53b118), 0);
    }
    else if (id == 0 || id == 1)
    {
        P scroll = s + (journal ? 0x114 : 0xfc);
        int page = at<int>(scroll, 0x4) + (id ? 1 : -1);
        if (page < 0 || page >= at<int>(scroll, 0x0))
            return;
        controlPaint::Paint paint(s);
        invoke(journal ? 0x43aca0 : gameEntry::restoreInventorySlider, s, paint.canvas);
        at<int>(scroll, 0x4) = page;
        if (journal)
            *game<short *>(0x56872d) = short(page);
        else
            *game<short *>(0x567d99) = short(page * at<int>(*game<P *>(0x53f578), 0x2fe));
        int extent = *game<int *>(journal ? 0x564830 : 0x564848);
        at<int>(scroll, 0x8) = at<int>(scroll, 0x0) > 1 ? page * extent / (at<int>(scroll, 0x0) - 1) : 0;
        invoke(journal ? 0x43a951 : gameEntry::inventoryScrollBounds, s);
        if (!journal)
            game<void(__cdecl *)()>(0x43fe7d)();
        auto draw = [&]() { invoke(journal ? 0x43abb4 : 0x43ee6d, s, paint.canvas); };
        if (id)
            draw();
        if (journal)
            invoke(gameEntry::refreshTravelView, *game<P *>(0x53b118), visible(s), -1);
        else
            refreshBag(s);
        if (!id)
            draw();
        if (!journal)
            game<void(__cdecl *)()>(0x43fc0d)();
    }
}
extern "C" void __fastcall ClickTravelJournal(P s, void *, P control, int)
{
    click(s, control, true);
}
extern "C" void __fastcall ClickInventoryList(P s, void *, P control, int)
{
    click(s, control, false);
}

extern "C" void __fastcall PressInventoryBag(P s, void *, int x, int y)
{
    if (at<int>(s, 0x90) == 3)
    {
        invoke(gameEntry::resumePanelTransition, s, 1, 1);
        return;
    }
    invoke(0x44026c, s);
    if (at<int>(s, 0xfc) > 0 && at<int>(s, 0x11c) < x && x < at<int>(s, 0x124) && at<int>(s, 0x120) < y &&
        y < at<int>(s, 0x128))
    {
        at<int>(s, 0x12c) = 1;
        invoke(gameEntry::setFocusCapture, gameAbi::slot(gameSlot::windows), s, 1);
        at<int>(s, 0x108) = y;
        at<int>(s, 0x10c) = at<int>(s, 0x104);
        return;
    }
    int slot;
    int item = invoke<int>(0x4678dc, *game<P *>(0x53f578), x - at<int>(s, 0x14), y - at<int>(s, 0x18), &slot);
    if (*game<int *>(0x53c7b8))
    {
        if (item == *game<int *>(0x53c7a4))
        {
            game<void(__cdecl *)()>(gameEntry::finishInventoryDrag)();
            refreshBag(s);
        }
    }
    else if (item != -1)
    {
        *game<int *>(0x53c7a4) = item;
        *game<int *>(0x53c7b0) = slot;
        game<void(__cdecl *)(int)>(0x43fa36)(item);
        refreshBag(s);
        game<void(__cdecl *)(int, int)>(0x43fd55)(x, y);
        game<void(__cdecl *)()>(0x43fc0d)();
    }
    else if (invoke<int>(0x43f525, s, x, y))
    {
        at<int>(s, 0x130) = 1;
        invoke(0x43f61d, s);
        invoke(0x4c860b, gameAbi::slot(gameSlot::windows), at<P>(s, 0x134));
    }
}
} // namespace dragPages

namespace dragPages {
extern "C" int __fastcall CombineBagItems(P bag,void *,int a,int from,int b,int to) {
    int low=a,high=b;
    if (low>high) std::swap(low,high);
    int result=-1;
    auto recipes=game<short *>(0x53f580);
    for (int i=0;i<35;++i,recipes+=3) {
        if (recipes[0]>low) break;
        if (recipes[0]==low && recipes[1]==high) { result=recipes[2]; break; }
    }
    if (result==-1) return result;
    invoke(0x468df4,bag,result);
    auto slots=game<short *>(0x567da1);
    P state=game<P>(0x567c17);
    state[a]=state[b]=2;
    state[result]=1;
    *game<P>(0x569631)=1;
    slots[from]=-1;
    slots[to]=short(result);
    invoke(0x468058,bag,result);
    invoke(0x468058,bag,a);
    auto animate=[&](int before,int after,int direction) {
        return invoke<int>(0x468733,bag,to-*game<short *>(0x567d99),before,after,direction);
    };
    if (!animate(b,a,-1) && !animate(-1,b,-1)) animate(-1,result,1);
    int retained=invoke<int>(0x4677ff,bag,a,b);
    if (retained>=0) {
        state[retained]=1;
        *game<P>(0x569631)=1;
        slots[from]=short(low);
    }
    if (retained!=a) invoke(0x467f7c,bag,a);
    if (retained!=b) invoke(0x467f7c,bag,b);
    if (result==109 || result==247) game<void(__cdecl *)(int)>(0x41bc19)(result==109?15:17);
    invoke(gameEntry::storeResumeSlot,game<P>(gameSlot::profile));
    return result;
}

extern "C" void __fastcall PaintBagPane(P s,void *,int redraw) {
    if (!redraw || (s[0x2c]&2)) return;
    int mode=at<int>(s,0x90);
    bool expanded=mode>=5 && mode<=7;
    if (!expanded && mode!=3 && mode!=9) return;
    bool preview=mode==3 && !at<int>(s,0x94);
    {
        controlPaint::Paint paint(s);
        game<void(__cdecl *)(P)>(gameEntry::enableDrawingKey)(paint.canvas);
        P image=at<P>(s,0x88);
        if (expanded) {
            int w=at<int>(image,8),h=at<int>(image,12);
            invoke(0x4a92cd,paint.canvas,Region{0,at<int>(s,0xd4),w,at<int>(s,0xdc)},image,Region{0,0,w,h});
        } else {
            Region source=at<Region>(image,0x20);
            source.left=abs(source.right-source.left)+1-(preview?6:at<int>(s,0x9c));
            auto dest=at<Region>(s,preview?0xb0:0xd0);
            invoke(gameEntry::copyCanvasRegion,paint.canvas,dest.left,dest.top,image,source);
        }
    }
    if (!preview)
        for (P child=at<P>(s,0x34);child;child=at<P>(child,0x3c)) dispatch(child,0x74,redraw);
}

static void moveThumb(P s,int pos,bool refresh) {
    controlPaint::Paint paint(s);
    game<void(__cdecl *)()>(0x43fe7d)();
    invoke(gameEntry::restoreInventorySlider,s,paint.canvas);
    at<int>(s,0x104)=pos;
    invoke(gameEntry::inventoryScrollBounds,s);
    invoke(0x43ee6d,s,paint.canvas);
    if (refresh) refreshBag(s);
    game<void(__cdecl *)()>(0x43fc0d)();
}

extern "C" void __fastcall MoveBagPointer(P s,void *,int x,int y) {
    auto &drag=*game<int *>(0x53c7b8);
    if (drag) game<void(__cdecl *)(int,int)>(0x43fd55)(x,y);
    P bag=*game<P *>(0x53f578);
    if (at<int>(s,0x12c)) {
        int range=*game<int *>(0x564848),pages=at<int>(s,0xfc);
        if (range<=0 || pages<=0) return;
        int pos=std::clamp(at<int>(s,0x10c)+y-at<int>(s,0x108),0,range);
        if (pos==at<int>(s,0x104)) return;
        int &page=at<int>(s,0x100),old=page;
        page=pos==range ? pages-1 : pages*pos/range;
        *game<short *>(0x567d99)=short(page*at<int>(bag,0x2fe));
        moveThumb(s,pos,old!=page);
        return;
    }
    if (!drag && !at<int>(s,0x130)) {
        int &hover=at<int>(s,0x110);
        auto timer=[&](int ms) {
            invoke(0x4c80db,puzzle::manager(),ms,20,s);
            at<int>(s,0x114)=1;
        };
        if (invoke<int>(0x43f525,s,x,y)) {
            if (hover!=-1) invoke(0x44026c,s);
            if (!at<int>(s,0x118) && !at<int>(s,0x114)) timer(200);
            hover=-1;
        } else {
            int slot{};
            int item=invoke<int>(0x4678dc,bag,x-at<int>(s,0x14),y-at<int>(s,0x18),&slot);
            if (item==-1 || item!=hover) {
                invoke(0x44026c,s);
                if (item!=-1) timer(100);
            }
            hover=item;
        }
    }
    invoke(0x406452,s,x,y);
}

extern "C" void __fastcall ReleaseBagPointer(P s,void *,int x,int y) {
    invoke(0x44026c,s);
    P bag=*game<P *>(0x53f578);
    int slot{};
    auto hit=[&] { return invoke<int>(0x4678dc,bag,x-at<int>(s,0x14),y-at<int>(s,0x18),&slot); };
    auto examine=[&](int item,bool reset) {
        auto &cue=at<int>(gameAbi::slot(gameSlot::script),0x98d);
        StopCue(gameAbi::slot(gameSlot::mixer),nullptr,cue);
        cue=-1;
        if (reset) invoke(gameEntry::setCursor,puzzle::manager(),5);
        invoke(0x42f600,bag,item);
        invoke(0x43f103,s,0);
        dispatch(gameAbi::slot(gameSlot::rootView),0x74,1);
    };
    if (at<int>(s,0x130)) {
        at<int>(s,0x130)=0;
        int item=hit();
        if (item!=-1) { examine(item,true); refreshBag(s); }
        else invoke(gameEntry::setCursor,puzzle::manager(),5);
        invoke(0x43f61d,s);
    } else if (at<int>(s,0x12c)) {
        invoke(0x4c7e43,puzzle::manager(),0);
        int pages=at<int>(s,0xfc);
        moveThumb(s,pages>1 ? at<int>(s,0x100)* *game<int *>(0x564848)/(pages-1) : 0,true);
        at<int>(s,0x12c)=0;
    } else if (*game<int *>(0x53c7b8)) {
        int mode=at<int>(s,0x90);
        if (mode==7) {
            invoke(gameEntry::foldPane,s,0);
            return dispatch(gameAbi::slot(gameSlot::rootView),0x3c,x,y);
        }
        int item=hit(),source=*game<int *>(0x53c7a4);
        if (item==source) return;
        game<void(__cdecl *)()>(gameEntry::finishInventoryDrag)();
        if (item!=-1) CombineBagItems(bag,nullptr,source,*game<int *>(0x53c7b0),item,slot);
        else if ((mode==5 || mode==6) && invoke<int>(0x43f525,s,x,y)) examine(source,false);
        refreshBag(s);
    }
}
}
